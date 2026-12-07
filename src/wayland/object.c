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
#include "request.h"

#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>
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

connection *
ObjectConnection(const object *Object)
{
	Assert(Object);
	display_object *DisplayObject =
		(display_object *) ToObject((wl_object *) Object->Wl.Display);
	return DisplayObject->Connection;
}

wl_display *
GetConnectionDisplay(connection *Connection)
{
	Assert(Connection);
	return (wl_display *) &Connection->Display->Object.Wl;
}

void
LinkQueue(object *Object, queue *Queue)
{
	Assert(Object);
	if (Queue && ObjectConnection(Object) != Queue->Connection) {
		ObjectError(
			Object,
			WL_CLIENT_ERROR_CROSSED_DISPLAYS,
			"cannot link the queue at %p because it belongs to a different "
			"display",
			&Queue->Wl
		);
		Queue = nullptr;
	}
	if (!Queue) Queue = ObjectConnection(Object)->Queue;
	AcquireQueue(Queue);
	ReleaseQueue(AtomicExchange(&Object->Wl.Queue, &Queue->Wl));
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
		(Ref >> OFFSET_SHIFT) & ~MASK(ALLOC_ALIGN_EXP),
		(Ref >> (REFCOUNT_BITS + 1)) & 1,
		(Ref >> REFCOUNT_BITS) & 1,
		Ref & MASK(REFCOUNT_BITS)
	};
}

static object_ref
NewObjectRef(const connection *Connection, const object *Object)
{
	Assert(Connection);
	Assert(Object);
	return PackRef((
		unpacked_ref
	){(usize) Object - (usize) Connection->Heap, false, false, 1});
}

static object *
GetUnpackedObject(const connection *Connection, unpacked_ref Unpacked)
{
	Assert(Connection);
	return (object *) ((u08 *) Connection->Heap + Unpacked.Offset);
}

display_object *
InitObjects(connection *Connection)
{
	Assert(Connection);
	Platform_LockMutex(&Connection->IdLock);

	Assert(!Connection->FreeIds);
	Connection->FreeIds =
		Heap_AllocateA(Connection->Heap, sizeof(object_id_range));

	*Connection->FreeIds = (object_id_range){
		nullptr,
		MIN_CLIENT_OBJECT_ID + 1,
		MIN_SERVER_OBJECT_ID - 1
	};

	Platform_UnlockMutex(&Connection->IdLock);

	return (display_object *) CreateObject(
		Connection,
		MIN_CLIENT_OBJECT_ID,
		0,
		WlDisplayInterface,
		&Connection->Queue->Wl
	);
}

u32
AllocateObjectId(connection *Connection)
{
	Platform_LockMutex(&Connection->IdLock);

	object_id_range *Range = Connection->FreeIds;
	if (!Range) {
		Platform_UnlockMutex(&Connection->IdLock);
		ConnectionError(
			Connection,
			WL_CLIENT_ERROR_TOO_MANY_OBJECTS,
			"already allocated all %u client ids",
			MIN_SERVER_OBJECT_ID - MIN_CLIENT_OBJECT_ID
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

	Platform_UnlockMutex(&Connection->IdLock);
	return Id;
}

static void
FreeObjectIdImmediately(connection *Connection, u32 Id)
{
	Platform_LockMutex(&Connection->IdLock);

	object_id_range **Range = &Connection->FreeIds;
	while (*Range && (*Range)->End + 1 < Id) Range = &(*Range)->Next;

	if (!*Range || Id < (*Range)->Start - 1) {
		object_id_range *NewRange =
			Heap_AllocateA(Connection->Heap, sizeof(*NewRange));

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

	Platform_UnlockMutex(&Connection->IdLock);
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
RegisterObject(connection *Connection, const object *Object)
{
	Assert(Connection);
	Assert(Object);

	usize Id		  = Object->Wl.Id;
	usize ChunkId	  = ObjectRefChunkId(Id);
	usize ChunkSize	  = ObjectRefChunkSize(Id);
	usize ChunkOffset = ObjectRefChunkOffset(Id);

	atomic object_ref *Chunk = ObjectRefChunk(Connection, ChunkId);
	if (!Chunk) {
		Platform_LockMutex(&Connection->IdLock);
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
		Platform_UnlockMutex(&Connection->IdLock);
	}

	object_ref Ref = NewObjectRef(Connection, Object);
	object_ref Old = AtomicExchange(&Chunk[ChunkOffset], Ref);
	Assert(!Old);
}

static object *
InitializeObject(
	connection		   *Connection,
	u32					Id,
	u32					Version,
	const wl_interface *Interface,
	wl_queue		   *WlQueue,
	void (* const atomic * const Events)(void),
	object *ShimBase
)
{
	AcquireQueue(ToQueue(WlQueue));

	bool IsDisplay = Id == 1 && !ShimBase;

	usize BuiltinsSize = Interface->BuiltinCount * sizeof(Interface->VTable[0]);
	usize ObjectSize =
		(IsDisplay ? sizeof(display_object) : sizeof(object)) + BuiltinsSize;
	object *Object = Heap_AllocateA(Connection->Heap, ObjectSize);

	if (!Version) Version = 1;

	display_object *DisplayObject =
		IsDisplay ? (display_object *) Object : Connection->Display;
	wl_display *Display = (wl_display *) &DisplayObject->Object.Wl;
	object	   *Base	= ShimBase ? ShimBase : Object;

	object ObjectDefn = {
		Base,
		{
			Id,
			Version,
			Interface,
			Display,
			WlQueue,
			nullptr,
			Interface->VTable + Interface->BuiltinCount,
			Events,
		}
	};

	if (IsDisplay)
		Mem_Cpy(Object, &(display_object){Connection, ObjectDefn}, ObjectSize);
	else Mem_Cpy(Object, &ObjectDefn, ObjectSize);

	Mem_Cpy(Object->Wl.Builtins, Interface->VTable, BuiltinsSize);

	return Object;
}

static void
DestroyRawObject(object *Object)
{
	Assert(Object);
	wl_queue *WlQueue = AtomicExchange(&Object->Wl.Queue, nullptr);
	if (WlQueue) ReleaseQueue(ToQueue(WlQueue));
	if (Object->Wl.Events) Heap_FreeA((void *) Object->Wl.Events);
	Heap_FreeA(Object);
}

object *
CreateObject(
	connection		   *Connection,
	u32					Id,
	u32					Version,
	const wl_interface *Interface,
	wl_queue		   *WlQueue
)
{
	Assert(Interface);

	object *Object;

	usize EventsSize = sizeof(Object->Wl.Events[0]) * Interface->EventCount;
	void *Events	 = nullptr;
	if (EventsSize) {
		Events = Heap_AllocateA(Connection->Heap, EventsSize);
		Mem_Set(Events, 0, EventsSize);
	}

	Object = InitializeObject(
		Connection,
		Id,
		Version,
		Interface,
		WlQueue,
		Events,
		nullptr
	);

	RegisterObject(Connection, Object);

	if (Interface->MaxVersion && Version > Interface->MaxVersion)
		ObjectError(
			Object,
			WL_CLIENT_ERROR_VERSION_NOT_SUPPORTED,
			"maximum version is v%u",
			Interface->MaxVersion
		);

	if (Interface->Deprecated)
		ObjectWarning(
			Object,
			WL_CLIENT_WARNING_OBJECT_DEPRECATED,
			"avoid creating deprecated objects"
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
	connection *Connection = ObjectConnection(Parent);
	wl_queue   *WlQueue	   = AtomicLoad(&Parent->Wl.Queue);

	if (!Id) Id = AllocateObjectId(Connection);
	if (!Version) Version = Parent->Wl.Version;

	return CreateObject(Connection, Id, Version, Interface, WlQueue);
}

object *
CreateShimObject(const object *Object)
{
	Assert(Object);
	connection *Connection = ObjectConnection(Object);

	wl_queue *WlQueue = AtomicLoad(&Object->Wl.Queue);

	AcquireObject(Connection, Object->Wl.Id);

	return InitializeObject(
		Connection,
		Object->Wl.Id,
		Object->Wl.Version,
		Object->Wl.Interface,
		WlQueue,
		nullptr,
		Object->Base
	);
}

object *
AcquireObject(const connection *Connection, u32 Id)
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
			ObjectError(
				GetUnpackedObject(Connection, Unpacked),
				WL_CLIENT_ERROR_TOO_MANY_OBJECT_REFS,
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
			ATOMIC_FENCE_LOAD
		);
		if (Success) return GetUnpackedObject(Connection, Unpacked);
	}
}

void
ReleaseObject(object *Object)
{
	Assert(Object);
	connection *Connection = ObjectConnection(Object);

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
					DestroyRawObject(Object);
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
	connection *Connection = ObjectConnection(Object);

	if (Object->Base != Object) {
		ReleaseObject(Object->Base);
		DestroyRawObject(Object);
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
			ReleaseQueue(AtomicExchange(&Object->Wl.Queue, nullptr));
			ReleaseObject(Object);
			return;
		}
	}
}

static void
HandleRequestV(const object *Object, u16 Opcode, va_list Args)
{
	Assert(Object);
	Assert(Object->Wl.Interface);
	Assert(Object->Wl.Interface->Requests);
	Assert(Opcode < Object->Wl.Interface->RequestCount);

	const wl_interface_method *Method = &Object->Wl.Interface->Requests[Opcode];

	connection *Connection = ObjectConnection(Object);
	request		Request	   = BeginRequest(Object, Opcode);

	WriteWord(&Request, Object->Wl.Id);
	WriteWord(&Request, Opcode);

	for (usize I = 1, CI = 0, AI = 0; I < Method->Format.Length; I++, AI++) {
		char C = Method->Format.Text[I];
		bool Nullable =
			I < Method->Format.Length - 1 && Method->Format.Text[I + 1] == '?';
		switch (C) {
			case 'i': WriteWord(&Request, VA_Next(Args, wl_int)); break;
			case 'u': WriteWord(&Request, VA_Next(Args, wl_uint)); break;
			case 'r': WriteWord(&Request, VA_Next(Args, wl_fixed)); break;

			case 'f':
				wl_file File = VA_Next(Args, wl_file);
				if (!WriteFile(&Request, File))
					RequestArgError(
						Object,
						Method,
						AI,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"file must be an open and valid file descriptor, not "
						"%d",
						File
					);
				break;

			case 's':
				if (Nullable) I++;
				string String = VA_Next(Args, string);

				if (!String.Text) {
					if (!Nullable)
						RequestArgError(
							Object,
							Method,
							AI,
							WL_CLIENT_ERROR_INVALID_ARGUMENT,
							"string cannot be null"
						);

					if (String.Length)
						RequestArgError(
							Object,
							Method,
							AI,
							WL_CLIENT_ERROR_INVALID_ARGUMENT,
							"string is null with a non-zero length of %zu",
							String.Length
						);

					WriteWord(&Request, 0);
					break;
				}

				if (!String.Length) {
					WriteWord(&Request, 1);
					WriteWord(&Request, 0);
					break;
				}

				usize NullByteIndex = String_FindCharFromLeft(String, 0);
				if (NullByteIndex != USIZE_MAX)
					RequestArgError(
						Object,
						Method,
						AI,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"string has an internal null byte at index %zu in %s",
						NullByteIndex,
						String
					);

				if (String.Encoding == STRING_ENCODING_ASCII
					|| String.Encoding == STRING_ENCODING_UTF8)
				{
					WriteWord(&Request, String.Length + 1);
					WriteWords(&Request, String.Length, String.Text);
					if (String.Length % 4 == 0) WriteWord(&Request, 0);
					break;
				}

				usize Length =
					String_GetTranscodedLength(String, STRING_ENCODING_UTF8);
				WriteWord(&Request, Length + 1);

				wl_uint Buffer[2] = {};
				usize	Offset	  = 0;
				while (String.Length) {
					u32	   C = String_NextCodepoint(&String);
					string B = CLEString(
						(c08 *) Buffer + Offset,
						sizeof(Buffer) - Offset,
						STRING_ENCODING_UTF8
					);
					Offset += String_WriteCodepoint(B, C);
					Assert(Offset <= sizeof(Buffer));
					if (Offset >= sizeof(Buffer[0])) {
						WriteWord(&Request, Buffer[0]);
						Buffer[0]  = Buffer[1];
						Buffer[1]  = 0;
						Offset	  -= sizeof(Buffer[0]);
					}
				}
				WriteWord(&Request, Buffer[0]);
				break;

			case 'a':
				wl_array Array = VA_Next(Args, wl_array);
				WriteWord(&Request, Array.Size);
				WriteWords(&Request, Array.Size, Array.Data);

			case 'n':
				Assert(Method->Constructors);
				const wl_interface *Interface = Method->Constructors[CI++];
				u32					Version	  = 0;
				if (!Interface) {
					Interface = VA_Next(Args, const wl_interface *);
					if (!Interface) {
						RequestArgError(
							Object,
							Method,
							AI,
							WL_CLIENT_ERROR_INVALID_ARGUMENT,
							"interface cannot be null"
						);
					} else {
						WriteWord(&Request, Interface->Name.Length + 1);
						WriteWords(
							&Request,
							Interface->Name.Length,
							Interface->Name.Text
						);
						if (Interface->Name.Length % 4 == 0)
							WriteWord(&Request, 0);
					}
					Version = VA_Next(Args, wl_uint);
					WriteWord(&Request, Version);
				}
				wl_object **New = VA_Next(Args, wl_object **);
				if (!New) {
					RequestArgError(
						Object,
						Method,
						AI,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"constructed object out-param cannot be null"
					);
				} else if (Interface) {
					object *NewObject =
						CreateChildObject(Object, Interface, Version, 0);
					*New = &NewObject->Wl;
					WriteWord(&Request, NewObject->Wl.Id);
				} else {
					// TODO: Is there any way to avoid returning a nullptr here?
					*New = nullptr;
				}
				break;

			case 'o':
				if (Nullable) I++;
				const wl_object *WlObject = VA_Next(Args, const wl_object *);
				if (!Nullable && !WlObject)
					RequestArgError(
						Object,
						Method,
						AI,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"object cannot be null"
					);
				if (WlObject
					&& ObjectConnection(ToObject(WlObject)) != Connection)
					RequestArgError(
						Object,
						Method,
						AI,
						WL_CLIENT_ERROR_CROSSED_DISPLAYS,
						"object cannot belong to another display"
					);
				WriteWord(&Request, WlObject ? WlObject->Id : 0);
				break;

			case 'd':
				if (Nullable) I++;
				wl_object *Destroyed = VA_Next(Args, wl_object *);
				if (!Nullable && !Destroyed)
					RequestArgError(
						Object,
						Method,
						AI,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"destructed object cannot be null"
					);
				if (Destroyed
					&& ObjectConnection(ToObject(Destroyed)) != Connection)
					RequestArgError(
						Object,
						Method,
						AI,
						WL_CLIENT_ERROR_CROSSED_DISPLAYS,
						"destructed object cannot belong to another display"
					);
				WriteWord(&Request, Destroyed ? Destroyed->Id : 0);
				if (Destroyed) DestroyObject(ToObjectMut(Destroyed)->Base);
				break;

			default: Assert(false);
		}
	}

	if (Request.IsTooLarge)
		RequestError(
			Object,
			Method,
			WL_CLIENT_ERROR_REQUEST_TOO_LARGE,
			"requests cannot be larger than %#x bytes",
			MAX_REQUEST_SIZE
		);

	EndRequest(&Request);
}

void
HandleRequest(const object *Object, u16 Opcode, ...)
{
	va_list List;
	VA_Start(List, Opcode);
	HandleRequestV(Object, Opcode, List);
	VA_End(List);
}

void
HandleDestroy(object *Object, u16 Opcode, ...)
{
	va_list List;
	VA_Start(List, Opcode);
	HandleRequestV(Object, Opcode, List);
	DestroyObject(Object->Base);
	VA_End(List);
}
