/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "event.h"
#include "io.h"
#include "protocol/wire.h"

#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>

object *
WlObjectToObject(wl_object *WlObject)
{
	Assert(WlObject);
	return (object *) ((u08 *) WlObject - OFFSET_OF(object, Wl));
}

connection *
GetObjectConnection(object *Object)
{
	object *DisplayObject = WlObjectToObject((wl_object *) Object->Wl.Display);
	const wl_interface *DisplayInterface = DisplayObject->Wl.Interface;

	usize DisplayMethodCount =
		DisplayInterface->RequestCount + DisplayInterface->EventCount;
	usize Offset = sizeof(object)
				 + sizeof(DisplayInterface->VTable[0]) * DisplayMethodCount;

	return (connection *) ((u08 *) DisplayObject + Offset);
}

void
LinkEventQueue(object *Object, wl_event_queue *WlEventQueue)
{
	if (!WlEventQueue) WlEventQueue = GetObjectConnection(Object)->EventQueue;
	AcquireEventQueue(WlEventQueue);
	ReleaseEventQueue(AtomicExchange(&Object->Wl.EventQueue, WlEventQueue));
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

void
FreeObjectId(connection *Connection, u32 Id)
{
	Platform_LockMutex(&Connection->Lock);

	Assert(Id > 0);
	Assert(Id < 0xFF000000);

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
ObjectRefChunkSize(u32 Id)
{
	if (Id >= MIN_SERVER_OBJECT_ID) Id -= MIN_SERVER_OBJECT_ID;
	usize Exp = Id ? IntrinBitScanReverse(Id) : 0;
	if (Exp < INITIAL_OBJECT_CAPACITY_EXP) Exp = INITIAL_OBJECT_CAPACITY_EXP;
	usize Size = (usize) 1 << Exp;
	if (Exp == 31) Size -= ~MIN_SERVER_OBJECT_ID;
	return Size;
}

static atomic usize *
ObjectRefChunk(const connection *Connection, usize ChunkId)
{ return AtomicLoad(&Connection->ObjectRefChunks[ChunkId]); }

static usize
ObjectRefChunkOffset(usize ChunkSize, u32 Id)
{ return Id & (ChunkSize - 1); }

static usize
MakeObjectRef(
	connection *Connection,
	object	   *Object,
	b08			Destroyed,
	usize		RefCount
)
{
	Assert((usize) Connection->Heap <= (usize) Object);
	Assert(Destroyed == 0 || Destroyed == 1);
	Assert(RefCount <= MASK(OBJECT_REFCOUNT_BITS));

	usize Offset = (usize) Object - (usize) Connection->Heap;
	Assert((Offset & MASK(ALLOC_ALIGN_EXP)) == 0);
	Assert(
		Offset < MASK(_WORD_SIZE + ALLOC_ALIGN_EXP - OBJECT_REFCOUNT_BITS - 1)
	);

	// TODO: Heap must be max 2^(WORD_SIZE - 8 + ALLOC_ALIGN_EXP)
	return (Offset << (OBJECT_REFCOUNT_BITS + 1 - ALLOC_ALIGN_EXP))
		 | (Destroyed << OBJECT_REFCOUNT_BITS)
		 | (RefCount & MASK(OBJECT_REFCOUNT_BITS));
}

static void
ParseObjectRef(
	connection *Connection,
	usize		Ref,
	object	  **ObjectOut,
	b08		   *DestroyedOut,
	usize	   *RefCountOut
)
{
	if (RefCountOut) *RefCountOut = Ref & MASK(OBJECT_REFCOUNT_BITS);
	if (DestroyedOut) *DestroyedOut = (Ref >> OBJECT_REFCOUNT_BITS) & 1;
	if (ObjectOut) {
		usize Offset  = (Ref >> (OBJECT_REFCOUNT_BITS + 1 - ALLOC_ALIGN_EXP));
		Offset		 &= ~MASK(ALLOC_ALIGN_EXP);
		*ObjectOut	  = (object *) ((u08 *) Connection->Heap + Offset);
	}
}

static void
RegisterObject(connection *Connection, object *Object)
{
	usize Id		  = Object->Wl.Id;
	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkSize	  = ObjectRefChunkSize(Id);
	usize ChunkOffset = ObjectRefChunkOffset(ChunkSize, Id);

	atomic usize *Chunk = ObjectRefChunk(Connection, ChunkId);
	if (!Chunk) {
		if (ChunkOffset == 0) {
			usize Size = ChunkSize * sizeof(Chunk[0]);
			Chunk	   = Heap_AllocateA(Connection->Heap, Size);
			Mem_Set(Chunk, 0, Size);
			atomic usize *OldChunk =
				AtomicExchange(&Connection->ObjectRefChunks[ChunkId], Chunk);
			Assert(!OldChunk);
		} else {
			while (!Chunk) Chunk = ObjectRefChunk(Connection, ChunkId);
		}
	}

	usize Old = AtomicExchange(
		&Chunk[ChunkOffset],
		MakeObjectRef(Connection, Object, FALSE, 1)
	);
	Assert(!Old);
}

object *
AcquireObject(connection *Connection, u32 Id)
{
	Assert(Connection);
	usize		  ChunkId	  = ObjectRefChunkId(Id);
	usize		  ChunkSize	  = ObjectRefChunkSize(Id);
	usize		  ChunkOffset = ObjectRefChunkOffset(ChunkSize, Id);
	atomic usize *Chunk		  = ObjectRefChunk(Connection, ChunkId);
	if (!Chunk) return NULL;

	usize Ref = AtomicLoad(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	while (TRUE) {
		if (!Ref) return NULL;

		object *Object;
		b08		Destroyed;
		usize	RefCount;
		ParseObjectRef(Connection, Ref, &Object, &Destroyed, &RefCount);

		if (Destroyed) return NULL;
		if (RefCount == MASK(OBJECT_REFCOUNT_BITS)) {
			ConnectionError(
				Connection,
				"Failed to acquire object %u: too many concurrent references "
				"(max %zu).",
				Id,
				MASK(OBJECT_REFCOUNT_BITS)
			);
			return NULL;
		}

		b08 Success = AtomicCompareExchange(
			&Chunk[ChunkOffset],
			&Ref,
			MakeObjectRef(Connection, Object, FALSE, RefCount + 1),
			ATOMIC_FENCE_LOAD
		);
		if (Success) return Object;
	}
}

void
ReleaseObject(object *Object, b08 Destroy)
{
	Assert(Object);
	connection	 *Connection  = GetObjectConnection(Object);
	usize		  Id		  = Object->Wl.Id;
	usize		  ChunkId	  = ObjectRefChunkId(Id);
	usize		  ChunkSize	  = ObjectRefChunkSize(Id);
	usize		  ChunkOffset = ObjectRefChunkOffset(ChunkSize, Id);
	atomic usize *Chunk		  = ObjectRefChunk(Connection, ChunkId);
	Assert(Chunk);

	usize Ref = AtomicLoad(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	while (TRUE) {
		b08	  Destroyed;
		usize RefCount;
		ParseObjectRef(Connection, Ref, NULL, &Destroyed, &RefCount);

		if (Destroy && Destroyed) return;
		if (RefCount == 1) {
			if (AtomicCompareExchange(&Chunk[ChunkOffset], &Ref, 0)) {
				LinkEventQueue(Object, NULL);
				if (Id == 1) DestroyConnection(Connection);
				Heap_FreeA(Object);
				return;
			}
		} else {
			Assert(RefCount);
			b08 Success = AtomicCompareExchange(
				&Chunk[ChunkOffset],
				&Ref,
				MakeObjectRef(
					Connection,
					Object,
					Destroy | Destroyed,
					RefCount - 1
				),
				ATOMIC_FENCE_STORE
			);
			if (Success) return;
		}
	}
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
	void *Events	 = Heap_AllocateA(Connection->Heap, EventsSize);
	Mem_Set(Events, 0, EventsSize);

	object ObjectDefn = {
		.Wl = {
			.Id		   = Id,
			.Version   = Version,
			.Interface = Interface,
			.Display   = Connection->Display,
			.EventQueue = EventQueue,
			.Requests = Interface->VTable,
			.Events = Events,
		},
	};

	object *Object;
	if (Id == 1) {
		display_object DisplayDefn = {
			.Object		= ObjectDefn,
			.Connection = Connection,
		};
		Object = Heap_AllocateA(Connection->Heap, sizeof(DisplayDefn));
		Mem_Cpy(Object, &DisplayDefn, sizeof(DisplayDefn));
	} else {
		Object = Heap_AllocateA(Connection->Heap, sizeof(ObjectDefn));
		Mem_Cpy(Object, &ObjectDefn, sizeof(ObjectDefn));
	}

	if (OldVersion < Version)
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
	if (!Id) return NULL;
	if (!Version) Version = Parent->Wl.Version;

	return CreateObject(Connection, Interface, Id, Version, EventQueue);
}
