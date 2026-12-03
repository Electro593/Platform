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
#include <util/memory.h>
#include <util/intrin.h>

object *
WlObjectToObject(wl_object *WlObject)
{
	Assert(WlObject);
	return (object *) ((u08 *) WlObject - OFFSET_OF(object, Wl));
}

display_object *
WlDisplayToDisplayObject(wl_display *WlDisplay)
{
	return (display_object *) ((u08 *) WlDisplay
							   - OFFSET_OF(display_object, Object.Wl));
}

connection *
GetObjectConnection(object *Object)
{ return WlDisplayToDisplayObject(Object->Wl.Display)->Connection; }

void
LinkEventQueue(object *Object, wl_event_queue *WlEventQueue)
{
	if (WlEventQueue) AcquireEventQueue(WlEventQueue);

	wl_event_queue *OldEventQueue =
		AtomicExchange(&Object->Wl.EventQueue, WlEventQueue);

	if (OldEventQueue) ReleaseEventQueue(OldEventQueue);
}

u32
AllocateObjectId(connection *Connection)
{
	Platform_LockMutex(&Connection->Lock);

	object_id_range *Range = Connection->FreeIds;
	if (!Range)
		ConnectionError(
			Connection,
			"Cannot allocate object id: all client ids are in use."
		);

	u32 Id = Range->Start;
	Range->Start++;
	if (Range->Start == Range->End) {
		Connection->FreeIds = Range->Next;
		Heap_FreeA(Range);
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
	} else if ((*Range)->End + 1 == Id) {
		object_id_range *Next = (*Range)->Next;
		if (Next && Next->Start == Id + 1) {
			(*Range)->End  = Next->End;
			(*Range)->Next = Next->Next;
			Heap_FreeA(Next);
		} else {
			(*Range)->End++;
		}
	} else {
		(*Range)->Start--;
	}

	Platform_UnlockMutex(&Connection->Lock);
}

static usize
ObjectRefChunkId(u32 Id)
{
	usize ChunkId = Id ? IntrinBitScanReverse(Id) + 1 : 0;
	if (ChunkId <= INITIAL_OBJECT_CAPACITY_EXP) ChunkId = 0;
	else ChunkId -= INITIAL_OBJECT_CAPACITY_EXP;
	return ChunkId;
}

static usize
ObjectRefChunkSize(usize ChunkId)
{
	if (ChunkId) ChunkId--;
	return (usize) 1 << (ChunkId + INITIAL_OBJECT_CAPACITY_EXP);
}

static _Atomic usize *
ObjectRefChunk(const connection *Connection, usize ChunkId)
{ return AtomicLoad(&Connection->ObjectRefChunks[ChunkId]); }

static usize
ObjectRefChunkOffset(usize ChunkSize, u32 Id)
{ return Id & (ChunkSize - 1); }

static void
RegisterObject(connection *Connection, object *Object)
{
	usize Id		  = Object->Wl.Id;
	usize ChunkId	  = ObjectRefChunkId(Object->Wl.Id);
	usize ChunkSize	  = ObjectRefChunkSize(ChunkId);
	usize ChunkOffset = ObjectRefChunkOffset(ChunkSize, Id);

	_Atomic usize *Chunk = ObjectRefChunk(Connection, ChunkId);
	if (!Chunk) {
		if (ChunkOffset == 0) {
			usize Size = ChunkSize * sizeof(Chunk[0]);
			Chunk	   = Heap_AllocateA(Connection->Heap, Size);
			Mem_Set(Chunk, 0, Size);
			AtomicStore(&Connection->ObjectRefChunks[ChunkId], Chunk);
		} else {
			while (!Chunk) Chunk = ObjectRefChunk(Connection, ChunkId);
		}
	}

	usize Offset = (usize) Object - (usize) Connection->Heap;
	Assert(!Chunk[ChunkOffset]);
	AtomicStore(&Chunk[ChunkOffset], (Offset << (8 - ALLOC_ALIGN_EXP)) | 1);
}

object *
AcquireObject(connection *Connection, u32 Id)
{
	Assert(Connection);

	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkSize	  = ObjectRefChunkSize(ChunkId);
	usize ChunkOffset = ObjectRefChunkOffset(ChunkSize, Id);

	_Atomic usize *Chunk = ObjectRefChunk(Connection, ChunkId);
	if (!Chunk) return NULL;

	usize Ref = AtomicLoad(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);

	while (TRUE) {
		if (!Ref) return NULL;

		usize Offset  = Ref & ~(usize) 0xFF;
		u08	  Count	  = Ref & 0xFF;
		usize NextRef = Offset | (Count + 1);
		if (Count == 0xFF)
			ConnectionError(
				Connection,
				"Failed to acquire object %d: too many concurrent references.",
				Id
			);

		b08 Success = AtomicCompareExchange(
			&Chunk[ChunkOffset],
			&Ref,
			NextRef,
			ATOMIC_FENCE_LOAD
		);

		// TODO: Heap must be max 2^(WORD_SIZE - 8 + ALLOC_ALIGN_EXP)
		if (Success)
			return (object *) ((usize) Connection->Heap
							   + (Offset >> (8 - ALLOC_ALIGN_EXP)));
	}
}

void
ReleaseObject(object *Object)
{
	Assert(Object);
	connection *Connection = GetObjectConnection(Object);

	usize Id		  = Object->Wl.Id;
	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkSize	  = ObjectRefChunkSize(ChunkId);
	usize ChunkOffset = ObjectRefChunkOffset(ChunkSize, Id);

	_Atomic usize *Chunk = ObjectRefChunk(Connection, ChunkId);

	usize Ref = AtomicLoad(&Chunk[ChunkOffset], ATOMIC_FENCE_NONE);
	while (TRUE) {
		u08 Count = Ref & 0xFF;

		if (Count == 1) {
			b08 Success = AtomicCompareExchange(&Chunk[ChunkOffset], &Ref, 0);

			if (Success) {
				LinkEventQueue(Object, NULL);
				Heap_FreeA(Object);
				return;
			}
		} else {
			Assert(Count);

			b08 Success = AtomicCompareExchange(
				&Chunk[ChunkOffset],
				&Ref,
				(Ref & ~(usize) 0xFF) | (Count - 1),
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
	u32					Version
)
{
	Assert(Interface);
	if (!Id) return NULL;

	usize RequestsSize = sizeof(Interface->VTable[0]) * Interface->RequestCount;
	usize EventsSize   = sizeof(Interface->VTable[0]) * Interface->EventCount;
	usize Size		   = sizeof(object) + RequestsSize + EventsSize;
	object *Object	   = Heap_AllocateA(Connection->Heap, Size);

	AcquireEventQueue(Connection->EventQueue);

	*Object = (object){
		.Wl = {
			.Id		   = Id,
			.Version   = Version,
			.Interface = Interface,
			.Display   = Connection->Display,
			.EventQueue = Connection->EventQueue,
		},
	};

	Mem_Cpy(Object->Wl.Methods, Interface->VTable, RequestsSize);
	Mem_Set(Object->Wl.Methods + Interface->RequestCount, 0, EventsSize);

	if (Object->Wl.Version == 0) Object->Wl.Version = 1;
	if (Interface->MaxVersion && Object->Wl.Version > Interface->MaxVersion) {
		ObjectWarning(
			Object,
			"Object will be downgraded to maximum version %d.",
			Interface->MaxVersion
		);
		Object->Wl.Version = Interface->MaxVersion;
	}
	if (Interface->Deprecated) ObjectWarning(Object, "Object is deprecated.");

	RegisterObject(Connection, Object);
	return Object;
}

object *
CreateClientObject(object *Parent, const wl_interface *Interface)
{
	Assert(Parent);
	connection *Connection = GetObjectConnection(Parent);
	return CreateObject(
		Connection,
		Interface,
		AllocateObjectId(Connection),
		Parent->Wl.Version
	);
}

void
DestroyObject(object *Object)
{
	if (!Object) return;
	if (AtomicExchange(&Object->Destroyed, TRUE)) return;
	ReleaseObject(Object);
}
