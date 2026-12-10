/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "object.h"

#include "client.h"
#include "event.h"
#include "request.h"

#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/string.h>
#include <wayland.h>
#include <wayland/core.h>

#define REFCOUNT_BITS (_WORD_SIZE == 64 ? 15 : 7)
#define OFFSET_SHIFT  (REFCOUNT_BITS + 2 - ALLOC_ALIGN_EXP)

typedef struct unpacked_ref {
	usize Offset;
	bool  Released;
	bool  Destroyed;
	u16	  RefCount;
	static_assert(REFCOUNT_BITS <= 16);
} unpacked_ref;

const object *
ToObject(const wl_object *WlObject)
{
	Assert(WlObject);
	return (const object *) ((u08 *) WlObject - OFFSET_OF(const object, Wl));
}

object *
ToObjectMut(wl_object *WlObject)
{
	Assert(WlObject);
	return (object *) ((u08 *) WlObject - OFFSET_OF(object, Wl));
}

static display_object *
ToDisplayObject(wl_display *WlDisplay)
{
	Assert(WlDisplay);
	object *Object = ToObjectMut((wl_object *) WlDisplay);
	return (display_object *) ((u08 *) Object
							   - OFFSET_OF(display_object, Object));
}

client *
ObjectClient(const object *Object)
{
	Assert(Object);
	return ToDisplayObject(Object->Wl.Display)->Client;
}

wl_display *
ClientDisplay(client *Client)
{
	Assert(Client);
	return (wl_display *) &Client->Display->Object.Wl;
}

// TODO: Make these const char * restrict
// TODO: Custom format attribute plugin to handle %s
static void
ObjectError(const object *Object, wl_client_error Code, char *Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);
	ClientErrorV(Object, Code, CString(Format), Args);
	VA_End(Args);
}

void
LinkQueue(object *Object, queue *Queue)
{
	Assert(Object);
	if (Queue && ObjectClient(Object) != Queue->Client) {
		ObjectError(
			Object,
			WL_CLIENT_ERROR_CROSSED_DISPLAYS,
			"cannot link the queue at %p because it belongs to a different "
			"display",
			&Queue->Wl
		);
		Queue = nullptr;
	}
	if (!Queue) Queue = ToQueue(AtomicFetch(&Object->Wl.Display->Queue));
	AcquireQueue(Queue);
	ReleaseQueue(ToQueue(AtomicExchange(&Object->Wl.Queue, &Queue->Wl)), false);
}

static usize
ObjectRefChunkId(u32 Id)
{
	usize Base = 0;
	if (Id >= MIN_SERVER_OBJECT_ID) {
		Base  = CLIENT_CHUNK_COUNT;
		Id	 -= MIN_SERVER_OBJECT_ID;
	}
	Id >>= INITIAL_OBJECT_CAPACITY_EXP;
	return Base + (Id ? IntrinBitScanReverse(Id) + 1 : 0);
}

static usize
ObjectRefChunkExp(u32 Id)
{
	if (Id >= MIN_SERVER_OBJECT_ID) Id -= MIN_SERVER_OBJECT_ID;
	usize Exp = Id ? IntrinBitScanReverse(Id) : 0;
	if (Exp < INITIAL_OBJECT_CAPACITY_EXP) Exp = INITIAL_OBJECT_CAPACITY_EXP;
	return Exp;
}

static usize
ObjectRefChunkSize(u32 Id)
{
	usize Exp  = ObjectRefChunkExp(Id);
	usize Size = (usize) 1 << Exp;
	if (Exp == 31) Size -= ~MIN_SERVER_OBJECT_ID + 1;
	return Size;
}

static usize
ObjectRefChunkOffset(u32 Id)
{ return Id & MASK(ObjectRefChunkExp(Id)); }

static atomic object_ref *
ObjectRefChunk(const client *Client, usize ChunkId)
{ return AtomicFetch(&Client->ObjectRefChunks[ChunkId]); }

static object_ref
PackRef(unpacked_ref Unpacked)
{
	// TODO: Heap cannot be larger than this max offset
	Assert(Unpacked.Offset <= MASK(_WORD_SIZE - OFFSET_SHIFT));
	Assert(!(Unpacked.Offset & MASK(ALLOC_ALIGN_EXP)));
	Assert(Unpacked.RefCount <= MASK(REFCOUNT_BITS));

	return (Unpacked.Offset << OFFSET_SHIFT)
		 | ((usize) Unpacked.Released << (REFCOUNT_BITS + 1))
		 | ((usize) Unpacked.Destroyed << REFCOUNT_BITS)
		 | Unpacked.RefCount;
}

static unpacked_ref
UnpackRef(object_ref Ref)
{
	return (unpacked_ref){
		(Ref >> OFFSET_SHIFT) & ~MASK(ALLOC_ALIGN_EXP),
		(Ref >> (REFCOUNT_BITS + 1)) & 1,
		(Ref >> REFCOUNT_BITS) & 1,
		Ref & MASK(REFCOUNT_BITS)
	};
}

static object_ref
NewObjectRef(const client *Client, const object *Object)
{
	Assert(Client);
	Assert(Object);
	return PackRef(
		(unpacked_ref){(usize) Object - (usize) Client->Heap, false, false, 1}
	);
}

static object *
GetUnpackedObject(const client *Client, unpacked_ref Unpacked)
{
	Assert(Client);
	return (object *) ((u08 *) Client->Heap + Unpacked.Offset);
}

u32
AllocateObjectId(client *Client)
{
	Platform_LockMutex(&Client->IdLock);

	object_id_range *Range = Client->FreeIds;
	if (!Range) {
		Platform_UnlockMutex(&Client->IdLock);
		ObjectError(
			&Client->Display->Object,
			WL_CLIENT_ERROR_TOO_MANY_OBJECTS,
			"already allocated all %u client ids",
			MIN_SERVER_OBJECT_ID - MIN_CLIENT_OBJECT_ID
		);
		return 0;
	}

	u32 Id = Range->Start;
	if (Range->Start >= Range->End) {
		Assert(Range->Start == Range->End);
		Client->FreeIds = Range->Next;
		Heap_FreeA(Range);
	} else {
		Range->Start++;
	}

	Platform_UnlockMutex(&Client->IdLock);
	return Id;
}

static void
FreeObjectIdImmediately(client *Client, u32 Id)
{
	Platform_LockMutex(&Client->IdLock);

	object_id_range **Range = &Client->FreeIds;
	while (*Range && (*Range)->End + 1 < Id) Range = &(*Range)->Next;

	if (!*Range || Id < (*Range)->Start - 1) {
		object_id_range *NewRange =
			Heap_AllocateA(Client->Heap, sizeof(*NewRange));

		*NewRange = (object_id_range){*Range, Id, Id};
		*Range	  = NewRange;
	} else if (Id == (*Range)->End + 1) {
		object_id_range *Next = (*Range)->Next;
		if (Next && Next->Start == Id + 1) {
			(*Range)->End  = Next->End;
			(*Range)->Next = Next->Next;
			Heap_FreeA(Next);
		} else {
			(*Range)->End++;
		}
	} else {
		Assert(Id == (*Range)->Start - 1);
		(*Range)->Start--;
	}

	Platform_UnlockMutex(&Client->IdLock);
}

void
FreeObjectId(client *Client, u32 Id)
{
	Assert(Client);
	Assert(Id > MIN_CLIENT_OBJECT_ID);
	Assert(Id < MIN_SERVER_OBJECT_ID);

	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Client, ChunkId);
	Assert(Chunk);

	object_ref Ref = AtomicFetch(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	while (true) {
		if (!Ref) {
			AtomicFence(ATOMIC_FENCE_FETCH);
			FreeObjectIdImmediately(Client, Id);
			return;
		}

		unpacked_ref Unpacked = UnpackRef(Ref);
		Assert(!Unpacked.Released);
		Unpacked.Released = true;

		bool Success = AtomicCompareExchange(
			&Chunk[ChunkOffset],
			&Ref,
			PackRef(Unpacked),
			ATOMIC_FENCE_NONE
		);
		if (Success) return;
	}
}

static void
RegisterObject(client *Client, const object *Object)
{
	Assert(Client);
	Assert(Object);

	usize Id		  = Object->Wl.Id;
	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkSize	  = ObjectRefChunkSize(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Client, ChunkId);
	if (!Chunk) {
		Platform_LockMutex(&Client->IdLock);
		Chunk = ObjectRefChunk(Client, ChunkId);
		if (!Chunk) {
			// TODO: Allow large allocs
			usize Size = ChunkSize * sizeof(Chunk[0]);
			Chunk	   = Heap_AllocateA(Client->Heap, Size);
			Mem_Set(Chunk, 0, Size);
			atomic object_ref *OldChunk =
				AtomicExchange(&Client->ObjectRefChunks[ChunkId], Chunk);
			Assert(!OldChunk);
		}
		Platform_UnlockMutex(&Client->IdLock);
	}

	object_ref Ref = NewObjectRef(Client, Object);
	object_ref Old = AtomicExchange(&Chunk[ChunkOffset], Ref);
	Assert(!Old);
}

static object *
InitializeObject(
	client			   *Client,
	u32					Id,
	u32					Version,
	const wl_interface *Interface,
	wl_queue		   *WlQueue,
	bool				IsShim
)
{
	bool IsDisplay = Id == MIN_CLIENT_OBJECT_ID && !IsShim;
	AcquireQueue(ToQueue(WlQueue));

	usize ObjectSize   = IsDisplay ? sizeof(display_object) : sizeof(object);
	usize BuiltinsSize = Interface->BuiltinCount * sizeof(Interface->VTable[0]);
	usize EventsSize   = Interface->EventCount * sizeof(Interface->VTable[0]);

	void *Data =
		Heap_AllocateA(Client->Heap, ObjectSize + BuiltinsSize + EventsSize);
	object *Object	 = IsDisplay ? &((display_object *) Data)->Object : Data;
	void   *Builtins = Object->Wl.Builtins;
	void   *Events	 = (u08 *) Builtins + BuiltinsSize;

	object Defn = {
		IsShim,
		{
			Id,
			Version ? Version : 1,
			Interface,
			IsDisplay ? (wl_display *) &Object->Wl
					  : Client->Display->Object.Wl.Display,
			WlQueue,
			nullptr,
			Interface->VTable + Interface->BuiltinCount,
			Events,
		}
	};

	Mem_Cpy(
		Data,
		IsDisplay ? (void *) &(display_object){Client, Defn} : &Defn,
		ObjectSize
	);
	Mem_Cpy(Builtins, Interface->VTable, BuiltinsSize);
	Mem_Set(Events, 0, EventsSize);

	if (IsDisplay) Client->Display = Data;
	return Object;
}

static void
DestroyRawObject(object *Object)
{
	Assert(Object);
	ReleaseQueue(ToQueue(AtomicExchange(&Object->Wl.Queue, nullptr)), false);
	Heap_FreeA(Object);
}

object *
CreateObject(
	client			   *Client,
	u32					Id,
	u32					Version,
	const wl_interface *Interface,
	wl_queue		   *WlQueue
)
{
	Assert(Interface);

	object *Object =
		InitializeObject(Client, Id, Version, Interface, WlQueue, false);

	if (Id) RegisterObject(Client, Object);

	if (Interface->MaxVersion && Version > Interface->MaxVersion)
		ObjectError(
			Object,
			WL_CLIENT_ERROR_VERSION_NOT_SUPPORTED,
			"maximum version is v%u",
			Interface->MaxVersion
		);

	return Object;
}

object *
CreateChildObject(
	const object	   *Parent,
	const wl_interface *Interface,
	u32					Version,
	u32					Id
)
{
	Assert(Parent);
	client	 *Client  = ObjectClient(Parent);
	wl_queue *WlQueue = AtomicFetch(&Parent->Wl.Queue);

	if (!Id) Id = AllocateObjectId(Client);
	if (!Version) Version = Parent->Wl.Version;

	return CreateObject(Client, Id, Version, Interface, WlQueue);
}

object *
CreateShimObject(const object *Object)
{
	Assert(Object);
	client *Client = ObjectClient(Object);

	object	 *Base	  = AcquireObject(Client, Object->Wl.Id);
	wl_queue *WlQueue = AtomicFetch(&Object->Wl.Queue);

	return InitializeObject(
		Client,
		Base ? Object->Wl.Id : 0,
		Object->Wl.Version,
		Object->Wl.Interface,
		WlQueue,
		Base
	);
}

void
InitObjects(client *Client)
{
	Assert(Client);
	Platform_LockMutex(&Client->IdLock);

	Client->FreeIds	 = Heap_AllocateA(Client->Heap, sizeof(object_id_range));
	*Client->FreeIds = (object_id_range){
		nullptr,
		MIN_CLIENT_OBJECT_ID + 1,
		MIN_SERVER_OBJECT_ID - 1
	};

	Platform_UnlockMutex(&Client->IdLock);

	queue *Queue = CreateQueue(Client);

	// TODO: Is there really no way to avoid this address-of-interface?
	CreateObject(
		Client,
		MIN_CLIENT_OBJECT_ID,
		0,
		&WlDisplayInterface,
		&Queue->Wl
	);
}

object *
GetObject(const client *Client, u32 Id)
{
	Assert(Client);
	if (!Id) return nullptr;

	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Client, ChunkId);
	if (!Chunk) return nullptr;

	object_ref Ref = AtomicFetch(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	Assert(Ref);

	unpacked_ref Unpacked = UnpackRef(Ref);
	if (Unpacked.Destroyed) return nullptr;
	return GetUnpackedObject(Client, Unpacked);
}

object *
AcquireObject(const client *Client, u32 Id)
{
	Assert(Client);

	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Client, ChunkId);
	if (!Chunk) return nullptr;

	object_ref Ref = AtomicFetch(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	while (true) {
		if (!Ref) return nullptr;

		unpacked_ref Unpacked = UnpackRef(Ref);
		if (Unpacked.Destroyed) return nullptr;
		if (Unpacked.RefCount == MASK(REFCOUNT_BITS)) {
			AtomicFence(ATOMIC_FENCE_FETCH);
			ObjectError(
				GetUnpackedObject(Client, Unpacked),
				WL_CLIENT_ERROR_TOO_MANY_REFS,
				"objects cannot have more than %zu concurrent shims and event "
				"references",
				MASK(REFCOUNT_BITS)
			);
			return nullptr;
		}
		Unpacked.RefCount++;

		bool Success = AtomicCompareExchange(
			&Chunk[ChunkOffset],
			&Ref,
			PackRef(Unpacked),
			ATOMIC_FENCE_FETCH
		);
		if (Success) return GetUnpackedObject(Client, Unpacked);
	}
}

void
ReleaseObject(client *Client, u32 Id, bool Destroy)
{
	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Client, ChunkId);
	Assert(Chunk);

	object_ref Ref = AtomicFetch(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	while (true) {
		if (Destroy && !Ref) return;
		Assert(Ref);

		unpacked_ref Unpacked = UnpackRef(Ref);
		Assert(Unpacked.RefCount);
		if (Destroy && Unpacked.Destroyed) return;
		Unpacked.Destroyed |= Destroy;
		Unpacked.RefCount--;

		object *Object = GetUnpackedObject(Client, Unpacked);

		bool Success;
		if (Unpacked.RefCount)
			Success = AtomicCompareExchange(
				&Chunk[ChunkOffset],
				&Ref,
				PackRef(Unpacked),
				ATOMIC_FENCE_STORE
			);
		else
			Success = AtomicCompareExchange(
				&Chunk[ChunkOffset],
				&Ref,
				0,
				ATOMIC_FENCE_FETCH
			);

		if (Success) {
			if (!Unpacked.RefCount) {
				Assert(Unpacked.Destroyed);

				if (Id == MIN_CLIENT_OBJECT_ID) {
					ReleaseQueue(ToQueue(AtomicFetch(&Object->Wl.Queue)), true);
					DestroyClient(Client);
				} else {
					if (Unpacked.Released) FreeObjectIdImmediately(Client, Id);
					DestroyRawObject(Object);
				}
			}
			return;
		}
	}
}

void
DestroyObject(object *Object, bool FollowShim)
{
	Assert(Object);
	client *Client = ObjectClient(Object);

	usize Id = Object->Wl.Id;
	if (!Id) {
		DestroyRawObject(Object);
		return;
	}

	if (Object->IsShim && !FollowShim) {
		DestroyRawObject(Object);
		ReleaseObject(Client, Id, false);
		return;
	}

	ReleaseObject(Client, Id, true);
}
