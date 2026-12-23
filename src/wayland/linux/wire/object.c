/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "object.h"

#include "client.h"
#include "macro.h"
#include "queue.h"

#include <linux.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/string.h>
#include <wayland/protocol/core.h>
#include <wayland/wire.h>

#define REFCOUNT_BITS (SIZE_BITS == 64 ? 15 : 7)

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

// FUTURE: Make these const char * restrict
// FUTURE: Custom format attribute plugin to handle %s
static void
ObjectError(const object *Object, wl_client_error Code, char *Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);
	ClientErrorV(ObjectClient(Object), Object, Code, CString(Format), Args);
	VA_End(Args);
}

queue *
AcquireObjectQueue(const object *Object)
{
	client *Client = ObjectClient(Object);
	Platform_LockMutex(&Client->QueueLock);

	queue	 *Queue	  = nullptr, *Redirect;
	wl_queue *WlQueue = AtomicFetch(&Object->Wl.Queue, ATOMIC_FENCE_NONE);
	if (WlQueue) {
		Queue = ToQueue(WlQueue);
		while ((Redirect = AtomicFetch(&Queue->Redirect))) Queue = Redirect;
		AcquireQueue(Queue);
	}

	Platform_UnlockMutex(&Client->QueueLock);
	return Queue;
}

void
LinkObjectQueue(object *Object, queue *Queue)
{
	client *Client = ObjectClient(Object);

	if (Queue && Client != Queue->Client) {
		ObjectError(
			Object,
			WL_CLIENT_ERROR_CROSSED_DISPLAYS,
			"cannot link the queue at %p because it belongs to a different "
			"display",
			&Queue->Wl
		);
		Queue = nullptr;
	}

	if (!Queue) Queue = Client->DefaultQueue;
	AcquireQueue(Queue);

	Platform_LockMutex(&Client->QueueLock);
	wl_queue *OldQueue = AtomicFetch(&Object->Wl.Queue, ATOMIC_FENCE_NONE);
	if (OldQueue)
		AtomicStore((wl_queue * atomic *) &Object->Wl.Queue, &Queue->Wl);
	Platform_UnlockMutex(&Client->QueueLock);

	ReleaseQueue(OldQueue ? ToQueue(OldQueue) : Queue, false);
}

static queue *
UnlinkObjectQueue(object *Object)
{
	client *Client = ObjectClient(Object);

	Platform_LockMutex(&Client->QueueLock);
	wl_queue *WlQueue = AtomicExchange(
		(wl_queue * atomic *) &Object->Wl.Queue,
		nullptr,
		ATOMIC_FENCE_NONE
	);
	Platform_UnlockMutex(&Client->QueueLock);

	return WlQueue ? ToQueue(WlQueue) : nullptr;
}

static usize
ObjectRefChunkId(u32 Id)
{
	usize Base = 0;
	if (Id >= MIN_SERVER_OBJECT_ID) {
		Base  = CLIENT_CHUNK_COUNT;
		Id	 -= MIN_SERVER_OBJECT_ID;
	}
	Id >>= CHUNK_COUNT_MIN_EXP;
	return Base + (Id ? IntrinBitScanReverse(Id) + 1 : 0);
}

static usize
ObjectRefChunkExp(u32 Id)
{
	if (Id >= MIN_SERVER_OBJECT_ID) Id -= MIN_SERVER_OBJECT_ID;
	usize Exp = Id ? IntrinBitScanReverse(Id) : 0;
	if (Exp < CHUNK_COUNT_MIN_EXP) Exp = CHUNK_COUNT_MIN_EXP;
	return Exp;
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
	return (Unpacked.Offset << (REFCOUNT_BITS + 2))
		 | ((usize) Unpacked.Released << (REFCOUNT_BITS + 1))
		 | ((usize) Unpacked.Destroyed << REFCOUNT_BITS)
		 | Unpacked.RefCount;
}

static unpacked_ref
UnpackRef(object_ref Ref)
{
	return (unpacked_ref){
		Ref >> (REFCOUNT_BITS + 2),
		(Ref >> (REFCOUNT_BITS + 1)) & 1,
		(Ref >> REFCOUNT_BITS) & 1,
		Ref & MASK(REFCOUNT_BITS)
	};
}

static object_ref
NewObjectRef(const client *Client, const object *Object)
{
	usize Offset = ((usize) Object - (usize) Client->Heap) >> SIZE_ALIGN_EXP;
	return PackRef((unpacked_ref){Offset, false, false, 1});
}

static object *
GetUnpackedObject(const client *Client, unpacked_ref Unpacked)
{
	return (object *) ((u08 *) Client->Heap
					   + (Unpacked.Offset << SIZE_ALIGN_EXP));
}

static usize
GetInterfaceOffset(client *Client, const wl_interface *Interface)
{
	if (WL_INTERFACES_START <= Interface && Interface < WL_INTERFACES_END) {
		usize Offset = (usize) Interface - (usize) WL_INTERFACES_START;
		return (Offset / sizeof(wl_interface)) << 1 | 1;
	}

	usize InterfaceCount = AtomicFetch(&Client->RegisteredInterfaceCount);
	for (usize I = 0; I < InterfaceCount; I++)
		if (Client->RegisteredInterfaces[I] == Interface) return I << 2 | 2;

	usize Offset =
		((usize) Interface >> 5) & MASK(SIZE_BITS - REFCOUNT_BITS - 4);
	if (Offset == ((usize) Interface >> 5)) return Offset << 2;

	return 0;
}

static const wl_interface *
GetUnpackedInterface(client *Client, usize Offset)
{
	if (Offset & 1) return WL_INTERFACES_START + (Offset >> 1);
	if (Offset & 2) return Client->RegisteredInterfaces[Offset >> 2];
	return (const wl_interface *) (Offset << 3);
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
		if (!NewRange) {
			ClientError(
				Client,
				WL_CLIENT_ERROR_NO_MEMORY,
				"failed to allocate %zu bytes for object id range",
				sizeof(*NewRange)
			);
			Platform_UnlockMutex(&Client->IdLock);
			return;
		}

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
		Assert(Ref);

		unpacked_ref Unpacked = UnpackRef(Ref);
		Assert(!Unpacked.Released);
		Unpacked.Released = true;

		bool Success = AtomicCompareExchange(
			&Chunk[ChunkOffset],
			&Ref,
			Unpacked.RefCount ? PackRef(Unpacked) : 0,
			Unpacked.RefCount ? ATOMIC_FENCE_NONE : ATOMIC_FENCE_FETCH
		);

		if (Success) {
			if (!Unpacked.RefCount) FreeObjectIdImmediately(Client, Id);
			return;
		}
	}
}

static atomic object_ref *
AllocateChunk(client *Client, u32 Id)
{
	usize ChunkId  = ObjectRefChunkId(Id);
	usize ChunkExp = ObjectRefChunkExp(Id);
	usize SizeExp  = ChunkExp + SIZE_ALIGN_EXP;

	usize Size = (usize) 1 << SizeExp;
	Size	   = ALIGN_UP(Size, 1 << Client->PageExp);

	void *Data = LinuxMMap(
		nullptr,
		Size,
		LINUX_PROT_READ | LINUX_PROT_WRITE,
		LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS | LINUX_MAP_NORESERVE,
		-1,
		0
	);
	if ((usize) Data >= (usize) -LINUX_MAX_ERRNO) {
		ClientError(
			Client,
			WL_CLIENT_ERROR_NO_MEMORY,
			"failed to allocate %zu bytes for object ref chunk",
			Size
		);
		return nullptr;
	}

	usize ChunkShift = 0;
	if (Client->PageExp > SizeExp)
		ChunkShift = Client->PageExp - CHUNK_SIZE_MIN_EXP;

	if (!ChunkShift) {
		AtomicStore(&Client->ObjectRefChunks[ChunkId], Data);
		return Data;
	}

	usize Base = 0;
	if (ChunkId < CLIENT_CHUNK_COUNT) {
		if (ChunkShift >= CLIENT_CHUNK_COUNT)
			ChunkShift = CLIENT_CHUNK_COUNT - 1;
	} else {
		if (ChunkShift >= SERVER_CHUNK_COUNT)
			ChunkShift = SERVER_CHUNK_COUNT - 1;
		Base = CLIENT_CHUNK_COUNT;
	}

	for (usize I = 0; I <= ChunkShift; I++) {
		usize Offset = I ? (usize) 1 << (CHUNK_SIZE_MIN_EXP + I - 1) : 0;
		AtomicStore(
			&Client->ObjectRefChunks[Base + I],
			(void *) ((u08 *) Data + Offset)
		);
	}

	return AtomicFetch(&Client->ObjectRefChunks[ChunkId]);
}

static bool
RegisterObject(client *Client, const object *Object)
{
	Assert(Client);
	Assert(Object);

	usize Id		  = Object->Wl.Id;
	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Client, ChunkId);
	if (!Chunk) {
		Platform_LockMutex(&Client->IdLock);
		Chunk = ObjectRefChunk(Client, ChunkId);
		if (!Chunk) Chunk = AllocateChunk(Client, Id);
		Platform_UnlockMutex(&Client->IdLock);
		if (!Chunk) return false;
	}

	object_ref Ref	  = NewObjectRef(Client, Object);
	object	  *Stored = GetUnpackedObject(Client, UnpackRef(Ref));
	// FUTURE: Arbitrary allocators will need a way to get the base
	if (Stored != Object) {
		ClientError(
			Client,
			WL_CLIENT_ERROR_NO_MEMORY,
			"the object at %p is more than %#zx bytes away from the heap's "
			"base",
			Object,
			MASK(SIZE_BITS - REFCOUNT_BITS - 2 + SIZE_ALIGN_EXP)
		);
		return false;
	}

	object_ref Old = AtomicExchange(&Chunk[ChunkOffset], Ref);
	Assert(!Old || Id >= MIN_SERVER_OBJECT_ID);
	return true;
}

static object *
InitializeObject(
	client			   *Client,
	u32					Id,
	u32					Version,
	const wl_interface *Interface,
	queue			   *Queue,
	bool				IsShim
)
{
	bool IsDisplay = Id == MIN_CLIENT_OBJECT_ID && !IsShim;
	if (!Queue) AcquireQueue(Queue = Client->DefaultQueue);

	usize ObjectSize   = IsDisplay ? sizeof(display_object) : sizeof(object);
	usize BuiltinsSize = Interface->BuiltinCount * sizeof(Interface->VTable[0]);
	usize EventsSize =
		IsShim ? 0 : Interface->EventCount * sizeof(Interface->VTable[0]);

	void *Data =
		Heap_AllocateA(Client->Heap, ObjectSize + BuiltinsSize + EventsSize);
	if (!Data) {
		ClientError(
			Client,
			WL_CLIENT_ERROR_NO_MEMORY,
			"failed to allocate %zu bytes for object",
			ObjectSize + BuiltinsSize + EventsSize
		);
		return nullptr;
	}

	object *Object	 = IsDisplay ? &((display_object *) Data)->Object : Data;
	void   *Builtins = Object->Wl.Builtins;
	void   *Events	 = IsShim ? nullptr : (u08 *) Builtins + BuiltinsSize;

	object Defn = {
		IsShim,
		{
			Id,
			Version ? Version : 1,
			Interface,
			IsDisplay ? (wl_display *) &Object->Wl
					  : Client->Display->Object.Wl.Display,
			&Queue->Wl,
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
	if (!IsShim) Mem_Set(Events, 0, EventsSize);

	return Object;
}

static object *
CreateObject(
	client			   *Client,
	u32					Id,
	u32					Version,
	const wl_interface *Interface,
	queue			   *Queue
)
{
	Assert(Interface);

	object *Object =
		InitializeObject(Client, Id, Version, Interface, Queue, false);
	if (!Object) return nullptr;

	if (Id && !RegisterObject(Client, Object)) {
		if (Id == MIN_CLIENT_OBJECT_ID)
			Heap_FreeA((u08 *) Object - OFFSET_OF(display_object, Object));
		else Heap_FreeA(Object);
		return nullptr;
	}

	if (!GetInterfaceOffset(Client, Interface))
		ObjectError(
			Object,
			WL_CLIENT_ERROR_UNKNOWN_INTERFACE,
			"interface %s must be registered before use",
			Interface->Name
		);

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
	client *Client = ObjectClient(Parent);
	queue  *Queue  = AcquireObjectQueue(Parent);

	if (!Id) Id = AllocateObjectId(Client);
	if (!Version) Version = Parent->Wl.Version;

	object *Object = CreateObject(Client, Id, Version, Interface, Queue);

	if (!Object) {
		if (!Queue) Queue = Client->DefaultQueue;
		ReleaseQueue(Queue, false);
	}

	return Object;
}

object *
CreateShimObject(const object *Object)
{
	Assert(Object);
	client *Client = ObjectClient(Object);

	object *Base  = AcquireObject(Client, Object->Wl.Id, nullptr);
	queue  *Queue = AcquireObjectQueue(Object);

	object *Shim = InitializeObject(
		Client,
		Base ? Object->Wl.Id : 0,
		Object->Wl.Version,
		Object->Wl.Interface,
		Queue,
		Base
	);

	if (!Shim) {
		if (!Queue) Queue = Client->DefaultQueue;
		if (Base) ReleaseObject(Client, Object->Wl.Id, false);
		ReleaseQueue(Queue, false);
	}

	return Shim;
}

display_object *
CreateDisplayObject(client *Client)
{
	Assert(Client);
	Platform_LockMutex(&Client->IdLock);

	Client->FreeIds = Heap_AllocateA(Client->Heap, sizeof(object_id_range));
	if (!Client->FreeIds) {
		ClientError(
			Client,
			WL_CLIENT_ERROR_NO_MEMORY,
			"failed to allocate %zu bytes for object id range",
			sizeof(object_id_range)
		);
		Platform_UnlockMutex(&Client->IdLock);
		return nullptr;
	}

	*Client->FreeIds = (object_id_range){
		nullptr,
		MIN_CLIENT_OBJECT_ID + 1,
		MIN_SERVER_OBJECT_ID - 1
	};

	Platform_UnlockMutex(&Client->IdLock);

	object *Object = CreateObject(
		Client,
		MIN_CLIENT_OBJECT_ID,
		0,
		WlDisplayInterface,
		nullptr
	);

	if (!Object) {
		ReleaseQueue(Client->DefaultQueue, false);
		return nullptr;
	}

	return (display_object *) ((u08 *) Object
							   - OFFSET_OF(display_object, Object));
}

void
FreeDisplayObject(struct client *Client)
{
	object_id_range *Range = Client->FreeIds;
	while (Range) {
		object_id_range *Next = Range->Next;
		Heap_FreeA(Range);
		Range = Next;
	}

	usize ChunkShift = 0;
	if (Client->PageExp > CHUNK_SIZE_MIN_EXP)
		ChunkShift = Client->PageExp - CHUNK_SIZE_MIN_EXP;

	void *Chunk = AtomicFetch(&Client->ObjectRefChunks[0], ATOMIC_FENCE_NONE);
	if (Chunk)
		LinuxMUnmap(Chunk, (usize) 1 << (ChunkShift + CHUNK_SIZE_MIN_EXP));
	for (usize I = ChunkShift + 1; I < CLIENT_CHUNK_COUNT; I++) {
		Chunk = AtomicFetch(&Client->ObjectRefChunks[I], ATOMIC_FENCE_NONE);
		if (Chunk)
			LinuxMUnmap(Chunk, (usize) 1 << (I - 1 + CHUNK_SIZE_MIN_EXP));
	}

	Chunk = AtomicFetch(
		&Client->ObjectRefChunks[CLIENT_CHUNK_COUNT],
		ATOMIC_FENCE_NONE
	);
	if (Chunk)
		LinuxMUnmap(Chunk, (usize) 1 << (ChunkShift + CHUNK_SIZE_MIN_EXP));
	for (usize I = ChunkShift + 1; I < SERVER_CHUNK_COUNT; I++) {
		Chunk = AtomicFetch(
			&Client->ObjectRefChunks[CLIENT_CHUNK_COUNT + I],
			ATOMIC_FENCE_NONE
		);
		if (Chunk)
			LinuxMUnmap(Chunk, (usize) 1 << (I - 1 + CHUNK_SIZE_MIN_EXP));
	}

	Heap_FreeA(Client->Display);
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
AcquireObject(client *Client, u32 Id, const wl_interface **InterfaceOut)
{
	Assert(Client);

	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Client, ChunkId);
	if (InterfaceOut) *InterfaceOut = nullptr;
	if (!Chunk) return nullptr;

	object_ref Ref = AtomicFetch(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	while (true) {
		unpacked_ref Unpacked = UnpackRef(Ref);
		if (!Unpacked.RefCount) {
			if (Ref && InterfaceOut)
				*InterfaceOut = GetUnpackedInterface(Client, Unpacked.Offset);
			return nullptr;
		}
		if (Unpacked.Destroyed && !InterfaceOut) return nullptr;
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

		if (Success) {
			object *Object = GetUnpackedObject(Client, Unpacked);
			if (InterfaceOut) *InterfaceOut = Object->Wl.Interface;
			if (Unpacked.Destroyed) {
				ReleaseObject(Client, Id, false);
				return nullptr;
			}
			return Object;
		}
	}
}

void
ReleaseObject(client *Client, u32 Id, bool Destroy)
{
	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Client, ChunkId);
	Assert(Chunk);

	queue *Queue = nullptr;

	bool Destroyed = false;

	object_ref Ref = AtomicFetch(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	while (true) {
		unpacked_ref Unpacked = UnpackRef(Ref);
		if (Destroy && (!Unpacked.RefCount || Unpacked.Destroyed)) return;
		Assert(Unpacked.RefCount);

		if (Destroy) {
			if (Unpacked.Destroyed) return;
			Unpacked.Destroyed = true;
		} else {
			Unpacked.RefCount--;
		}

		object *Object = GetUnpackedObject(Client, Unpacked);
		if (!Unpacked.RefCount && !Unpacked.Released)
			Unpacked.Offset = GetInterfaceOffset(Client, Object->Wl.Interface);

		bool Success = AtomicCompareExchange(
			&Chunk[ChunkOffset],
			&Ref,
			!Unpacked.RefCount && Unpacked.Released ? 0 : PackRef(Unpacked),
			Unpacked.RefCount ? ATOMIC_FENCE_STORE : ATOMIC_FENCE_FULL
		);

		if (Success) {
			if (Destroy) {
				Queue = UnlinkObjectQueue(Object);
				if (Id == MIN_CLIENT_OBJECT_ID) DestroyClient(Client);
				Destroyed = true;
				Destroy	  = false;
				continue;
			}

			if (!Unpacked.RefCount) {
				Assert(Unpacked.Destroyed);
				if (Unpacked.Released) FreeObjectIdImmediately(Client, Id);
				if (Id == MIN_CLIENT_OBJECT_ID)
					ReleaseQueue(Client->DefaultQueue, false);
				else Heap_FreeA(Object);
			}

			if (Queue) ReleaseQueue(Queue, false);
			if (Id == MIN_CLIENT_OBJECT_ID && Destroyed) {
				usize QueueCount = AtomicFetch(&Client->QueueCount);
				if (QueueCount > 1)
					ClientError(
						Client,
						WL_CLIENT_ERROR_CLEANUP,
						"there are still %zu queue(s) being kept alive by "
						"unfreed objects",
						QueueCount - 1
					);
				if (!AtomicSubFetch(&Client->QueueCount, 1)) FreeClient(Client);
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
	if (!Id || (Object->IsShim && !FollowShim)) {
		queue *Queue = UnlinkObjectQueue(Object);
		Heap_FreeA(Object);
		if (Id) ReleaseObject(Client, Id, false);
		if (Queue) ReleaseQueue(Queue, false);
		return;
	}

	ReleaseObject(Client, Id, true);
}
