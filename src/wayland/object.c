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
#include "protocol/wire.h"

#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <util/string.h>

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
WlObjectToObject(const wl_object *WlObject)
{
	Assert(WlObject);
	return (const object *) ((u08 *) WlObject - OFFSET_OF(const object, Wl));
}

object *
WlObjectToObjectMut(wl_object *WlObject)
{
	Assert(WlObject);
	return (object *) ((u08 *) WlObject - OFFSET_OF(object, Wl));
}

connection *
GetObjectConnection(const object *Object)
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
NewObjectRef(const connection *Connection, const object *Object)
{
	Assert(Connection);
	Assert(Object);
	return PackRef((unpacked_ref){
		.Offset	  = (usize) Object - (usize) Connection->Heap,
		.RefCount = 1,
	});
}

static object *
GetUnpackedObject(const connection *Connection, unpacked_ref Unpacked)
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
			"has too many client objects (max %u)",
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

static object *
InitializeObject(
	connection		   *Connection,
	u32					Id,
	u32					Version,
	const wl_interface *Interface,
	wl_event_queue	   *EventQueue,
	void (* const atomic * const Events)(void),
	bool IsShim
)
{
	AcquireEventQueue(EventQueue);

	usize	ObjectSize = Id == 1 ? sizeof(display_object) : sizeof(object);
	object *Object	   = Heap_AllocateA(Connection->Heap, ObjectSize);

	object ObjectDefn = {
		.Wl = {
			.Id		   = Id,
			.Version   = Version ? Version : 1,
			.Interface = IsShim ? nullptr : Interface,
			.Display   = !IsShim && Id == 1 ? (wl_display*)Object : Connection->Display,
			.EventQueue = EventQueue,
			.CreateShim = Interface->VTable.CreateShim,
			.LinkEventQueue = Interface->VTable.LinkEventQueue,
			.DestroyClient = Interface->VTable.DestroyClient,
			.Requests = Interface->VTable.Requests,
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

	return Object;
}

object *
CreateObject(
	connection		   *Connection,
	u32					Id,
	u32					Version,
	const wl_interface *Interface,
	wl_event_queue	   *EventQueue
)
{
	Assert(Interface);
	Assert(Id);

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
		EventQueue,
		Events,
		false
	);

	RegisterObject(Connection, Object);

	if (Interface->MaxVersion && Version > Interface->MaxVersion) {
		ObjectError(
			Object,
			"has a maximum version of v%u",
			Version,
			Interface->MaxVersion
		);
		DestroyObject(Object);
		return NULL;
	}

	if (Interface->Deprecated) {
		ObjectError(Object, "is deprecated");
		DestroyObject(Object);
		return NULL;
	}

	return Object;
}

object *
CreateChildObject(
	const object	   *Parent,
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

	return CreateObject(Connection, Id, Version, Interface, EventQueue);
}

object *
CreateShimObject(const object *Object)
{
	Assert(Object);
	connection *Connection = GetObjectConnection(Object);

	Object = AcquireObject(Connection, Object->Wl.Id);
	if (!Object) return nullptr;

	return InitializeObject(
		Connection,
		Object->Wl.Id,
		Object->Wl.Version,
		Object->Wl.Interface,
		Object->Wl.EventQueue,
		nullptr,
		true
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
				"has too many references (max %zu)",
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

bool
HandleRequest(const object *Object, u16 Opcode, ...)
{
	Assert(Object);
	Assert(Object->Wl.Interface);
	Assert(Object->Wl.Interface->Requests);
	Assert(Opcode < Object->Wl.Interface->RequestCount);

	const wl_interface_method *Method = &Object->Wl.Interface->Requests[Opcode];
	string					   Format = Method->Format;

	va_list Args;
	VA_Start(Args, Opcode);

	usize WordCount = 2;
	usize FileCount = 0;

	usize CI = 0;
	usize AI = 0;
	for (usize I = 0; I < Format.Length; I++) {
		char C		  = Format.Text[I];
		bool Nullable = I < Format.Length - 1 && Format.Text[I + 1] == '?';
		switch (C) {
			case 'i':
				VA_Next(Args, wl_int);
				WordCount++;
				break;
			case 'u':
				VA_Next(Args, wl_uint);
				WordCount++;
				break;
			case 'r':
				VA_Next(Args, wl_fixed);
				WordCount++;
				break;
			case 'f':
				VA_Next(Args, wl_file);
				FileCount++;
				break;
			case 's':
				string String = VA_Next(Args, string);
				if (!Nullable && !String.Text) {
					RequestArgError(Object, Method, AI, "cannot be null");
					return false;
				}
				usize NullByteIndex = String_FindCharFromLeft(String, 0);
				if (NullByteIndex == USIZE_MAX) {
					RequestArgError(
						Object,
						Method,
						AI,
						"has an internal null byte at index %zu in %s",
						NullByteIndex,
						String
					);
					return false;
				}
				WordCount++;
				if (String.Text) WordCount += (String.Length + 4) / 4;
				if (Nullable) I++;
				break;
			case 'a':
				wl_array Array = VA_Next(Args, wl_array);
				WordCount++;
				WordCount += (Array.Size + 3) / 4;
				break;
			case 'n':
				Assert(Method->Constructors);
				const wl_interface *Interface = Method->Constructors[CI++];
				if (!Interface) {
					Interface = VA_Next(Args, const wl_interface *);
					if (!Interface) {
						RequestArgError(Object, Method, AI, "cannot be null");
						return false;
					}
					WordCount++;
					WordCount += (Interface->Name.Length + 4) / 4;
					VA_Next(Args, wl_uint);
					WordCount++;
				}
				if (!VA_Next(Args, wl_object **)) {
					RequestArgError(Object, Method, AI, "cannot be null");
					return false;
				}
				WordCount++;
				break;
			case 'o':
				const wl_object *WlObject = VA_Next(Args, const wl_object *);
				if (!Nullable && !WlObject) {
					RequestArgError(Object, Method, AI, "cannot be null");
					return false;
				}
				WordCount++;
				if (Nullable) I++;
				break;
			case 'd':
				VA_Next(Args, wl_object *);
				if (!Nullable && !WlObject) {
					RequestArgError(Object, Method, AI, "cannot be null");
					return false;
				}
				WordCount++;
				if (Nullable) I++;
				break;
			default: Assert(false);
		}
		AI++;
	}

	VA_End(Args);

	connection *Connection = GetObjectConnection(Object);
	message		Message;
	if (!ReserveMessage(Connection, WordCount, FileCount, &Message))
		return false;

	VA_Start(Args, Opcode);

	CI = 0;
	for (usize I = 0; I < Format.Length; I++) {
		char C = Format.Text[I];
		if (I < Format.Length - 1 && Format.Text[I + 1] == '?') I++;
		switch (C) {
			case 'i': WriteWord(Message, VA_Next(Args, wl_int)); break;
			case 'u': WriteWord(Message, VA_Next(Args, wl_uint)); break;
			case 'r': WriteWord(Message, VA_Next(Args, wl_fixed)); break;
			case 'f': WriteFile(Message, VA_Next(Args, wl_file)); break;
			case 's':
				string String = VA_Next(Args, string);
				if (!String.Text) {
					WriteWord(Message, 0);
					break;
				}

				WriteWord(Message, String.Length + 1);
				if (String.Encoding == STRING_ENCODING_ASCII
					|| String.Encoding == STRING_ENCODING_UTF8)
				{
					WriteWords(Message, String.Length, String.Text);
					if (String.Length % 4 == 0) WriteWord(Message, 0);
					break;
				}

				char  Buffer[2 * sizeof(wl_uint)];
				usize Offset = 0;
				while (String.Length) {
					u32	   C = String_NextCodepoint(&String);
					string B = CLEString(
						Buffer + Offset,
						sizeof(Buffer) - Offset,
						STRING_ENCODING_UTF8
					);
					Offset += String_WriteCodepoint(B, C);
					Assert(Offset <= sizeof(Buffer));
					while (Offset >= sizeof(wl_uint)) {
						WriteWord(Message, *(wl_uint *) Buffer);
						Offset -= sizeof(wl_uint);
					}
				}
				Mem_Set(Buffer + Offset, 0, sizeof(wl_uint) - Offset);
				WriteWord(Message, *(wl_uint *) Buffer);
				break;
			case 'a':
				wl_array Array = VA_Next(Args, wl_array);
				WriteWord(Message, Array.Size);
				WriteWords(Message, Array.Size, Array.Data);
				break;
			case 'n':
				const wl_interface *Interface = Method->Constructors[CI++];
				u32					Version	  = 0;
				if (!Interface) {
					Interface	= VA_Next(Args, const wl_interface *);
					Version		= VA_Next(Args, wl_uint);
					string Name = Interface->Name;
					WriteWord(Message, Name.Length + 1);
					WriteWords(Message, Name.Length, Name.Text);
					if (Name.Length % 4 == 0) WriteWord(Message, 0);
					WriteWord(Message, Version);
				}
				object *New = CreateChildObject(Object, Interface, 0, Version);
				*VA_Next(Args, wl_object **) = &New->Wl;
				WriteWord(Message, New->Wl.Id);
				break;
			case 'o':
				const wl_object *WlObject = VA_Next(Args, const wl_object *);
				WriteWord(Message, WlObject ? WlObject->Id : 0);
				break;
			case 'd':
				wl_object *Destroyed = VA_Next(Args, wl_object *);
				WriteWord(Message, Destroyed ? Destroyed->Id : 0);
				DestroyObject(WlObjectToObjectMut(Destroyed));
				break;
		}
	}

	VA_End(Args);
	CommitMessage(Message);

	return true;
}
