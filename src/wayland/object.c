/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "object.h"

#include "connection.h"
#include "event.h"
#include "io.h"
#include "protocol/wire.h"

#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>

#define REFCOUNT_BITS (_WORD_SIZE == 64 ? 15 : 7)
#define OFFSET_SHIFT  (REFCOUNT_BITS + 2 - ALLOC_ALIGN_EXP)

typedef struct unpacked_ref {
	usize Offset;
	bool  Released;
	bool  Destroyed;
	u16	  RefCount;
	static_assert(REFCOUNT_BITS <= 16);
} unpacked_ref;

object *
WlObjectToObject(wl_object *WlObject)
{
	Assert(WlObject);
	return (object *) ((u08 *) WlObject - OFFSET_OF(object, Wl));
}

connection *
GetObjectConnection(object *Object)
{
	Assert(Object);
	display_object *DisplayObject =
		(display_object *) WlObjectToObject((wl_object *) Object->Wl.Display);
	return DisplayObject->Connection;
}

void
LinkEventQueue(object *Object, wl_event_queue *WlEventQueue)
{
	Assert(Object);
	if (!WlEventQueue) WlEventQueue = GetObjectConnection(Object)->EventQueue;
	AcquireEventQueue(WlEventQueue);
	ReleaseEventQueue(AtomicExchange(&Object->Wl.EventQueue, WlEventQueue));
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
ObjectRefChunk(const connection *Connection, usize ChunkId)
{ return AtomicLoad(&Connection->ObjectRefChunks[ChunkId]); }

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
		.Offset	   = (Ref >> OFFSET_SHIFT) & ~MASK(ALLOC_ALIGN_EXP),
		.Released  = (Ref >> (REFCOUNT_BITS + 1)) & 1,
		.Destroyed = (Ref >> REFCOUNT_BITS) & 1,
		.RefCount  = Ref & MASK(REFCOUNT_BITS),
	};
}

static object_ref
NewObjectRef(connection *Connection, object *Object)
{
	Assert(Connection);
	Assert(Object);
	return PackRef((unpacked_ref){
		.Offset	  = (usize) Object - (usize) Connection->Heap,
		.RefCount = 1,
	});
}

static object *
GetUnpackedObject(connection *Connection, unpacked_ref Unpacked)
{
	Assert(Connection);
	return (object *) ((u08 *) Connection->Heap + Unpacked.Offset);
}

u32
AllocateObjectId(connection *Connection)
{
	Platform_LockMutex(&Connection->Lock);

	object_id_range *Range = Connection->FreeIds;
	if (!Range) {
		Platform_UnlockMutex(&Connection->Lock);
		ConnectionError(
			Connection,
			"Cannot allocate object id: all client ids are in use."
		);
		return 0;
	}

	u32 Id = Range->Start;
	if (Range->Start >= Range->End) {
		Assert(Range->Start == Range->End);
		Connection->FreeIds = Range->Next;
		Heap_FreeA(Range);
	} else {
		Range->Start++;
	}

	Platform_UnlockMutex(&Connection->Lock);
	return Id;
}

static void
FreeObjectIdImmediately(connection *Connection, u32 Id)
{
	Platform_LockMutex(&Connection->Lock);

	object_id_range **Range = &Connection->FreeIds;
	while (*Range && (*Range)->End + 1 < Id) Range = &(*Range)->Next;

	if (!*Range || Id < (*Range)->Start - 1) {
		object_id_range *NewRange =
			Heap_AllocateA(Connection->Heap, sizeof(*NewRange));

		*NewRange = (object_id_range){ .Start = Id, .End = Id, .Next = *Range };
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

	Platform_UnlockMutex(&Connection->Lock);
}

void
FreeObjectId(connection *Connection, u32 Id)
{
	Assert(Connection);
	Assert(Id > MIN_CLIENT_OBJECT_ID);
	Assert(Id < MIN_SERVER_OBJECT_ID);

	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Connection, ChunkId);
	Assert(Chunk);

	object_ref Ref = AtomicLoad(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	while (true) {
		if (!Ref) {
			AtomicFence(ATOMIC_FENCE_LOAD);
			FreeObjectIdImmediately(Connection, Id);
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
RegisterObject(connection *Connection, object *Object)
{
	Assert(Connection);
	Assert(Object);

	usize Id		  = Object->Wl.Id;
	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkSize	  = ObjectRefChunkSize(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Connection, ChunkId);
	if (!Chunk) {
		Platform_LockMutex(&Connection->Lock);
		Chunk = ObjectRefChunk(Connection, ChunkId);
		if (!Chunk) {
			// TODO: Allow large allocs
			usize Size = ChunkSize * sizeof(Chunk[0]);
			Chunk	   = Heap_AllocateA(Connection->Heap, Size);
			Mem_Set(Chunk, 0, Size);
			atomic object_ref *OldChunk =
				AtomicExchange(&Connection->ObjectRefChunks[ChunkId], Chunk);
			Assert(!OldChunk);
		}
		Platform_UnlockMutex(&Connection->Lock);
	}

	object_ref Ref = NewObjectRef(Connection, Object);
	object_ref Old = AtomicExchange(&Chunk[ChunkOffset], Ref);
	Assert(!Old);
}

object *
CreateObject(
	connection		   *Connection,
	const wl_interface *Interface,
	u32					Id,
	u32					Version,
	wl_event_queue	   *EventQueue
)
{
	Assert(Interface);
	Assert(Id);

	AcquireEventQueue(EventQueue);

	u32 OldVersion = Version;
	if (!Version) Version = 1;
	if (Interface->MaxVersion && Version > Interface->MaxVersion)
		Version = Interface->MaxVersion;

	usize EventsSize = sizeof(Interface->VTable[0]) * Interface->EventCount;
	void *Events	 = nullptr;
	if (EventsSize) {
		Events = Heap_AllocateA(Connection->Heap, EventsSize);
		Mem_Set(Events, 0, EventsSize);
	}

	usize	ObjectSize = Id == 1 ? sizeof(display_object) : sizeof(object);
	object *Object	   = Heap_AllocateA(Connection->Heap, ObjectSize);
	object ObjectDefn = {
		.Wl = {
			.Id		   = Id,
			.Version   = Version,
			.Interface = Interface,
			.Display   = Id == 1 ? (wl_display*)Object : Connection->Display,
			.EventQueue = EventQueue,
			.Requests = Interface->VTable,
			.Events = Events,
		},
	};

	if (Id == 1) {
		Mem_Cpy(
			Object,
			&(display_object){ .Object = ObjectDefn, .Connection = Connection },
			ObjectSize
		);
	} else {
		Mem_Cpy(Object, &ObjectDefn, ObjectSize);
	}

	if (Version < OldVersion)
		ObjectWarning(
			Object,
			"Object was downgraded from requested version %u.",
			OldVersion
		);
	if (Interface->Deprecated) ObjectWarning(Object, "Object is deprecated.");

	RegisterObject(Connection, Object);
	return Object;
}

object *
CreateChildObject(
	object			   *Parent,
	const wl_interface *Interface,
	u32					Id,
	u32					Version
)
{
	Assert(Parent);
	connection	   *Connection = GetObjectConnection(Parent);
	wl_event_queue *EventQueue = AtomicLoad(&Parent->Wl.EventQueue);

	if (!Id) Id = AllocateObjectId(Connection);
	if (!Id) return nullptr;
	if (!Version) Version = Parent->Wl.Version;

	return CreateObject(Connection, Interface, Id, Version, EventQueue);
}

object *
AcquireObject(connection *Connection, u32 Id)
{
	Assert(Connection);

	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Connection, ChunkId);
	if (!Chunk) return nullptr;

	object_ref Ref = AtomicLoad(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	while (true) {
		if (!Ref) return nullptr;

		unpacked_ref Unpacked = UnpackRef(Ref);
		if (Unpacked.Destroyed) return nullptr;
		if (Unpacked.RefCount == MASK(REFCOUNT_BITS)) {
			ConnectionError(
				Connection,
				"Failed to acquire object %u: too many concurrent references "
				"(max %zu).",
				Id,
				MASK(REFCOUNT_BITS)
			);
			return nullptr;
		}
		Unpacked.RefCount++;

		bool Success = AtomicCompareExchange(
			&Chunk[ChunkOffset],
			&Ref,
			PackRef(Unpacked),
			ATOMIC_FENCE_LOAD
		);
		if (Success) return GetUnpackedObject(Connection, Unpacked);
	}
}

void
ReleaseObject(object *Object)
{
	Assert(Object);
	connection *Connection = GetObjectConnection(Object);

	usize Id		  = Object->Wl.Id;
	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Connection, ChunkId);
	Assert(Chunk);

	object_ref Ref = AtomicLoad(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	while (true) {
		Assert(Ref);

		unpacked_ref Unpacked = UnpackRef(Ref);
		Assert(Unpacked.RefCount);
		Unpacked.RefCount--;

		if (Unpacked.RefCount) {
			bool Success = AtomicCompareExchange(
				&Chunk[ChunkOffset],
				&Ref,
				PackRef(Unpacked),
				ATOMIC_FENCE_STORE
			);
			if (Success) return;
		} else {
			Assert(Unpacked.Destroyed);
			if (AtomicCompareExchange(&Chunk[ChunkOffset], &Ref, 0)) {
				if (Id == 1) {
					DestroyConnection(Connection);
				} else {
					if (Unpacked.Released)
						FreeObjectIdImmediately(Connection, Id);
					if (Object->Wl.Events)
						Heap_FreeA((void *) Object->Wl.Events);
					Heap_FreeA(Object);
				}
				return;
			}
		}
	}
}

void
DestroyObject(object *Object)
{
	Assert(Object);
	connection *Connection = GetObjectConnection(Object);

	if (!Object->Wl.Interface) {
		ReleaseEventQueue(AtomicExchange(&Object->Wl.EventQueue, nullptr));
		ReleaseObject(Object);
		Heap_FreeA(Object);
		return;
	}

	usize Id		  = Object->Wl.Id;
	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Connection, ChunkId);
	Assert(Chunk);

	object_ref Ref = AtomicLoad(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	while (true) {
		if (!Ref) return;

		unpacked_ref Unpacked = UnpackRef(Ref);
		if (Unpacked.Destroyed) return;
		Unpacked.Destroyed = true;

		object_ref Packed = PackRef(Unpacked);
		if (AtomicCompareExchange(&Chunk[ChunkOffset], &Ref, Packed)) {
			ReleaseEventQueue(AtomicExchange(&Object->Wl.EventQueue, nullptr));
			ReleaseObject(Object);
			return;
		}
	}
}

object *
CreateWrapperObject(object *Object)
{
	Assert(Object);
	connection *Connection = GetObjectConnection(Object);

	Object = AcquireObject(Connection, Object->Wl.Id);
	Assert(Object);

	AcquireEventQueue(Object->Wl.EventQueue);

	object *Wrapper = Heap_AllocateA(Connection->Heap, sizeof(object));
	Mem_Cpy(Wrapper, &(object){
		.Wl = {
			.Id		   = Object->Wl.Id,
			.Version   = Object->Wl.Version,
			.Display   = Object->Wl.Display,
			.EventQueue = Object->Wl.EventQueue,
		},
	}, sizeof(object));

	return Wrapper;
}
