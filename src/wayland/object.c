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

	wl_event_queue *_Atomic OldEventQueue = __atomic_load_n(
		(wl_event_queue **) &Object->Wl.EventQueue,
		__ATOMIC_ACQUIRE
	);

	while (TRUE) {
		b08 Success = __atomic_compare_exchange_n(
			(wl_event_queue **) &Object->Wl.EventQueue,
			(wl_event_queue **) &OldEventQueue,
			WlEventQueue,
			TRUE,
			__ATOMIC_ACQ_REL,
			__ATOMIC_RELAXED
		);

		if (Success) {
			if (OldEventQueue) ReleaseEventQueue(OldEventQueue);
			return;
		}
	}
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
	usize ChunkId = Id ? 32 - __builtin_clz(Id) : 0;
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
{
	return (_Atomic usize *) __atomic_load_n(
		(usize **) &Connection->ObjectRefChunks[ChunkId],
		__ATOMIC_ACQUIRE
	);
}

static usize
ObjectRefChunkOffset(usize ChunkSize, u32 Id)
{ return Id & (ChunkSize - 1); }

static void
RegisterObject(connection *Connection, object *Object)
{
	usize Id		  = Object->Wl.Id;
	usize ChunkId	  = ObjectRefChunkId(Object->Wl.Id);
	usize ChunkOffset = ObjectRefChunkOffset(ChunkId, Id);

	_Atomic usize *Chunk = ObjectRefChunk(Connection, ChunkId);
	if (!Chunk) {
		if (ChunkOffset == 0) {
			usize ChunkSize = ObjectRefChunkSize(ChunkId);

			Chunk = Heap_AllocateA(Connection->Heap, ChunkSize);
			Mem_Set(Chunk, 0, ChunkSize);

			__atomic_store_n(
				(usize **) &Connection->ObjectRefChunks[ChunkId],
				(usize *) Chunk,
				__ATOMIC_RELEASE
			);
		} else {
			while (!Chunk) Chunk = ObjectRefChunk(Connection, ChunkId);
		}
	}

	usize Offset = (usize) Object - (usize) Connection->Heap;
	__atomic_store_n(
		(usize *) &Chunk[ChunkOffset],
		(Offset << (8 - ALLOC_ALIGN_EXP)) | 1,
		__ATOMIC_RELEASE
	);
}

object *
AcquireObject(connection *Connection, u32 Id)
{
	Assert(Connection);

	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkOffset = ObjectRefChunkOffset(ChunkId, Id);

	_Atomic usize *Chunk = ObjectRefChunk(Connection, ChunkId);
	if (!Chunk) return NULL;

	usize Ref =
		__atomic_load_n((usize *) &Chunk[ChunkOffset], __ATOMIC_ACQUIRE);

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

		b08 Success = __atomic_compare_exchange_n(
			(usize *) &Chunk[ChunkOffset],
			&Ref,
			NextRef,
			TRUE,
			__ATOMIC_ACQUIRE,
			__ATOMIC_RELAXED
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
	usize ChunkOffset = ObjectRefChunkOffset(ChunkId, Id);

	_Atomic usize *Chunk = ObjectRefChunk(Connection, ChunkId);

	usize Ref =
		__atomic_load_n((usize *) &Chunk[ChunkOffset], __ATOMIC_ACQUIRE);
	while (TRUE) {
		u08 Count = Ref & 0xFF;

		if (Count == 1) {
			b08 Success = __atomic_compare_exchange_n(
				(usize *) &Chunk[ChunkOffset],
				&Ref,
				0,
				TRUE,
				__ATOMIC_ACQ_REL,
				__ATOMIC_RELAXED
			);

			if (Success) {
				if (Object->Wl.EventQueue)
					ReleaseEventQueue(Object->Wl.EventQueue);
				Heap_FreeA(Object);
				return;
			}
		} else {
			Assert(Count);

			b08 Success = __atomic_compare_exchange_n(
				(usize *) &Chunk[ChunkOffset],
				&Ref,
				(Ref & ~(usize) 0xFF) | (Count - 1),
				TRUE,
				__ATOMIC_RELEASE,
				__ATOMIC_RELAXED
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
	if (__atomic_exchange_n(&Object->Destroyed, TRUE, __ATOMIC_ACQ_REL)) return;
	ReleaseObject(Object);
}
