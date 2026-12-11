/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "event.h"

#include "client.h"
#include "timeout.h"

#include <platform/linux/linux.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <util/string.h>
#include <wayland.h>
#include <wayland/object.h>

queue *
ToQueue(wl_queue *WlQueue)
{
	Assert(WlQueue);
	return (queue *) ((u08 *) WlQueue - OFFSET_OF(queue, Wl));
}

static bool
WlQueueNext(wl_queue *This, s32 Timeout)
{ return This && NextEvent(ToQueue(This), StartTimeout(Timeout)); }

static void
WlQueueDestroy(wl_queue *This)
{
	if (!This) return;
	ReleaseQueue(ToQueue(This), true);
}

static usize
GetArgSize(char C)
{
	switch (C) {
		case 'i': return sizeof(wl_int);
		case 'u': return sizeof(wl_uint);
		case 'r': return sizeof(wl_fixed);
		case 'f': return sizeof(wl_file);
		case 's': return sizeof(wl_string);
		case 'a': return sizeof(wl_array);
		case 'n': return sizeof(wl_object *);
		case 'o': return sizeof(wl_object *);
		case 'd': return sizeof(wl_object *);
		default : Assert(false); return 0;
	}
}

static void
GetArgData(
	client *Client,
	event  *Event,
	usize  *CI,
	usize  *WI,
	usize  *FI,
	char	C,
	void   *DataOut
)
{
	wl_uint *Words = Event->Data;
	wl_file *Files = (wl_file *) (Event->Data + Event->WordCount);

	switch (C) {
		case 'i':
			wl_int Int = Words[(*WI)++];
			if (DataOut) *(wl_int *) DataOut = Int;
			break;
		case 'u':
			wl_uint Uint = Words[(*WI)++];
			if (DataOut) *(wl_uint *) DataOut = Uint;
			break;
		case 'r':
			wl_fixed Fixed = Words[(*WI)++];
			if (DataOut) *(wl_fixed *) DataOut = Fixed;
			break;
		case 'f':
			wl_file File = Files[(*FI)++];
			if (DataOut) *(wl_file *) DataOut = File;
			break;
		case 's':
			usize StringLength = Words[(*WI)++];
			void *StringText   = &Words[*WI];
			*WI += ALIGN_UP(StringLength, sizeof(wl_uint)) / sizeof(wl_uint);
			if (DataOut) {
				if (StringLength)
					*(wl_string *) DataOut = CLEString(
						StringText,
						StringLength - 1,
						STRING_ENCODING_UTF8
					);
				else *(wl_string *) DataOut = NString();
			}
			break;
		case 'a':
			usize ArraySize = Words[(*WI)++];
			void *ArrayData = &Words[*WI];
			*WI += ALIGN_UP(ArraySize, sizeof(wl_uint)) / sizeof(wl_uint);
			if (DataOut)
				*(wl_array *) DataOut =
					WlArray(ArraySize, ArraySize ? ArrayData : nullptr);
			break;
		case 'n':
			const wl_interface *Interface =
				Event->Method->Constructors[(*CI)++];
			if (!Interface) {
				usize NameLength = Words[(*WI)++];
				*WI += ALIGN_UP(NameLength, sizeof(wl_uint)) / sizeof(wl_uint);
				(*WI)++;
			}
			u32 NewId = Words[(*WI)++];
			if (DataOut)
				*(wl_object **) DataOut = &GetObject(Client, NewId)->Wl;
			break;
		case 'o':
			u32 ObjectId = Words[(*WI)++];
			if (DataOut) {
				object *Object			= GetObject(Client, ObjectId);
				*(wl_object **) DataOut = Object ? &Object->Wl : nullptr;
			}
			break;
		case 'd':
			u32 DestroyedId = Words[(*WI)++];
			if (DataOut) {
				object *Object			= GetObject(Client, DestroyedId);
				*(wl_object **) DataOut = Object ? &Object->Wl : nullptr;
			}
			break;
		default: Assert(false);
	}

	if (!*WI) (*WI)++;
}

static void
DestroyEvent(client *Client, event *Event, bool Dispatched, bool Handled)
{
	Assert(Client);
	Assert(Event);

	wl_uint *Words = Event->Data;
	wl_file *Files = (wl_file *) (Event->Data + Event->WordCount);

	string Format = Event->Method->Format;
	for (usize I = 1, CI = 0, WI = 0, FI = 0; I < Format.Length; I++) {
		char C = Format.Text[I];
		if (I < Format.Length - 1 && Format.Text[I + 1] == '?') I++;
		switch (C) {
			case 'i': WI++; break;
			case 'u': WI++; break;
			case 'r': WI++; break;
			case 'f':
				if (!Handled) Sys_Close(Files[FI++]);
				break;
			case 's':
				usize StringLength = Words[WI++];
				WI += ALIGN_UP(StringLength, sizeof(wl_uint)) / sizeof(wl_uint);
				break;
			case 'a':
				usize ArraySize = Words[WI++];
				WI += ALIGN_UP(ArraySize, sizeof(wl_uint)) / sizeof(wl_uint);
				break;
			case 'n':
				const wl_interface *Interface =
					Event->Method->Constructors[CI++];
				if (!Interface) {
					usize NameLength = Words[WI++];
					WI +=
						ALIGN_UP(NameLength, sizeof(wl_uint)) / sizeof(wl_uint);
					WI++;
				}
				u32 NewId = Words[WI++];
				if (NewId) {
					if (!Handled) ReleaseObject(Client, NewId, true);
					ReleaseObject(Client, NewId, false);
				}
				break;
			case 'o':
				u32 ObjectId = Words[WI++];
				if (ObjectId) ReleaseObject(Client, ObjectId, false);
				break;
			case 'd':
				u32 DestroyedId = Words[WI++];
				if (DestroyedId) {
					if (Dispatched) ReleaseObject(Client, DestroyedId, true);
					ReleaseObject(Client, DestroyedId, false);
				}
				break;
			default: Assert(false);
		}
	}

	if (Event->ObjectId) {
		if (Format.Text[0] == 'd' && Dispatched)
			ReleaseObject(Client, Event->ObjectId, true);
		ReleaseObject(Client, Event->ObjectId, false);
	}

	Heap_FreeA(Event);
}

queue *
CreateQueue(client *Client)
{
	Assert(Client);
	queue QueueDefn = {
		.Client = Client,
		.Ref	= 1 << 1 | 0,
		.Wl		= {WlQueueNext, WlQueueDestroy}
	};

	queue *Queue = Heap_AllocateA(Client->Heap, sizeof(QueueDefn));
	if (!Queue) {
		ClientError(
			Client,
			WL_CLIENT_ERROR_NO_MEMORY,
			"failed to allocate %zu bytes for queue",
			sizeof(QueueDefn)
		);
		return AtomicFetch(
			&Client->Display->Object.Wl.Queue,
			ATOMIC_FENCE_NONE
		);
	}
	Mem_Cpy(Queue, &QueueDefn, sizeof(QueueDefn));

	Platform_CreateMutex(&Queue->EventLock);
	AtomicAddFetch(&Client->QueueCount, 1, ATOMIC_FENCE_NONE);
	return Queue;
}

static void
QueueError(queue *Queue, wl_client_error Code, char *Format, ...)
{
	Assert(Queue);
	va_list Args;
	VA_Start(Args, Format);
	Stack_Push();
	ClientErrorV(
		&Queue->Client->Display->Object,
		Code,
		FStringL("in queue at %p: %s", &Queue->Wl, CString(Format)),
		Args
	);
	Stack_Pop();
	VA_End(Args);
}

void
AcquireQueue(queue *Queue)
{
	Assert(Queue);

	usize Ref = AtomicFetch(&Queue->Ref, ATOMIC_FENCE_NONE);
	while (true) {
		usize RefCount	= Ref >> 1;
		bool  Destroyed = Ref & 1;
		Assert(RefCount);

		if (RefCount == ((usize) -1 >> 1)) {
			QueueError(
				Queue,
				WL_CLIENT_ERROR_TOO_MANY_REFS,
				"queue cannot have more than %u linked objects",
				(usize) -1 >> 1
			);
			return;
		}
		RefCount++;

		bool Success = AtomicCompareExchange(
			&Queue->Ref,
			&Ref,
			RefCount << 1 | Destroyed,
			ATOMIC_FENCE_NONE
		);
		if (Success) return;
	}
}

void
ReleaseQueue(queue *Queue, bool Destroy)
{
	Assert(Queue);
	client *Client = Queue->Client;

	usize Ref = AtomicFetch(&Queue->Ref, ATOMIC_FENCE_NONE);
	while (true) {
		usize RefCount	= Ref >> 1;
		bool  Destroyed = Ref & 1;
		Assert(RefCount);

		if (Destroy) {
			if (Destroyed) return;
			Destroyed = true;
		} else {
			RefCount--;
		}

		bool Success;
		if (RefCount) {
			Success = AtomicCompareExchange(
				&Queue->Ref,
				&Ref,
				RefCount << 1 | Destroyed,
				ATOMIC_FENCE_STORE
			);
		} else {
			Success =
				AtomicCompareExchange(&Queue->Ref, &Ref, 0, ATOMIC_FENCE_FETCH);
		}

		if (Success) {
			if (Destroy) {
				Platform_LockMutex(&Queue->EventLock);
				while (Queue->Next) {
					event *Event = Queue->Next;
					Queue->Next	 = Event->Next;
					DestroyEvent(Client, Event, false, false);
				}
				Queue->Last = nullptr;
				Platform_UnlockMutex(&Queue->EventLock);
				WakeReaders(Client);
				Destroy = false;
				continue;
			}

			if (!RefCount) {
				Assert(Destroyed);
				Platform_DestroyMutex(&Queue->EventLock);
				Heap_FreeA(Queue);
				AtomicSubFetch(&Client->QueueCount, 1, ATOMIC_FENCE_STORE);
			}
			return;
		}
	}
}

event *
ReadEvent(client *Client)
{
	event *Event = Client->PartialEvent;

	if (!Event) {
		if (Client->InWordsSize < 2 * sizeof(wl_uint)) return nullptr;

		wl_uint *Words = (wl_uint *) (Client->InWords + Client->InWordsBase);
		Assert((usize) Words % sizeof(wl_uint) == 0);

		u32 ObjectId		= Words[0];
		u16 Opcode			= Words[1] & 0xFFFF;
		u16 WordsSizeNeeded = Words[1] >> 16;
		if (WordsSizeNeeded < 2 * sizeof(wl_uint)) {
			ClientError(
				Client,
				WL_CLIENT_ERROR_BAD_EVENT,
				"event size %u must be at least %u bytes",
				WordsSizeNeeded,
				2 * sizeof(wl_uint)
			);
			return nullptr;
		}
		if (WordsSizeNeeded % sizeof(wl_uint)) {
			ClientError(
				Client,
				WL_CLIENT_ERROR_BAD_EVENT,
				"event size %u must be aligned to %u bytes",
				WordsSizeNeeded,
				sizeof(wl_uint)
			);
			return nullptr;
		}

		const wl_interface *Interface;
		object *Object = AcquireObject(Client, Words[0], &Interface);
		if (!Interface) {
			ClientError(
				Client,
				WL_CLIENT_ERROR_BAD_EVENT,
				"object %u does not exist",
				ObjectId
			);
			return nullptr;
		}
		if (!Object) ObjectId = 0;

		if (Opcode >= Interface->EventCount) {
			ClientError(
				Client,
				WL_CLIENT_ERROR_BAD_EVENT,
				"event has opcode %d, but %s has only %d events",
				Opcode,
				Interface->Name,
				Interface->EventCount
			);
			return nullptr;
		}
		const wl_interface_method *Method = &Interface->Events[Opcode];

		usize FileCount = 0;
		for (usize I = 0; I < Method->Format.Length; I++)
			if (Method->Format.Text[I] == 'f') FileCount++;
		usize FilesSizeNeeded = FileCount * sizeof(wl_file);

		Client->InWordsSize -= 2 * sizeof(wl_uint);
		Client->InWordsBase += 2 * sizeof(wl_uint);
		Client->InWordsBase &= Client->BufferSize - 1;
		WordsSizeNeeded		-= 2 * sizeof(wl_uint);
		u16 WordCount		 = WordsSizeNeeded / sizeof(wl_uint);

		usize EventSize = sizeof(event) + WordsSizeNeeded + FilesSizeNeeded;
		Event			= Heap_AllocateA(Client->Heap, EventSize);
		if (!Event) {
			ClientError(
				Client,
				WL_CLIENT_ERROR_NO_MEMORY,
				"failed to allocate %zu bytes for event",
				EventSize
			);
			return nullptr;
		}

		*Event = (event){
			nullptr,
			Method,
			ObjectId,
			Opcode,
			WordCount,
			FileCount,
		};

		Client->PartialEvent		 = Event;
		Client->EventWordBytesNeeded = WordsSizeNeeded;
		Client->EventFileBytesNeeded = FilesSizeNeeded;
	}

	wl_uint *Words = Event->Data;
	wl_file *Files = (wl_file *) (Event->Data + Event->WordCount);
	static_assert(sizeof(Words[0]) == sizeof(Files[0]));

	if (Client->EventWordBytesNeeded || Client->EventFileBytesNeeded) {
		usize WordBytesToCopy = Client->EventWordBytesNeeded;
		usize FileBytesToCopy = Client->EventFileBytesNeeded;
		if (WordBytesToCopy > Client->InWordsSize)
			WordBytesToCopy = Client->InWordsSize;
		if (FileBytesToCopy > Client->InFilesSize)
			FileBytesToCopy = Client->InFilesSize;

		Mem_Cpy(
			(u08 *) (Words + Event->WordCount) - Client->EventWordBytesNeeded,
			Client->InWords + Client->InWordsBase,
			WordBytesToCopy
		);
		Mem_Cpy(
			(u08 *) (Files + Event->FileCount) - Client->EventFileBytesNeeded,
			Client->InFiles + Client->InFilesBase,
			FileBytesToCopy
		);

		Client->InWordsSize -= WordBytesToCopy;
		Client->InFilesSize -= FileBytesToCopy;
		Client->InWordsBase += WordBytesToCopy;
		Client->InFilesBase += FileBytesToCopy;
		Client->InWordsBase &= Client->BufferSize - 1;
		Client->InFilesBase &= Client->BufferSize - 1;

		Client->EventWordBytesNeeded -= WordBytesToCopy;
		Client->EventFileBytesNeeded -= FileBytesToCopy;
		if (Client->EventWordBytesNeeded || Client->EventFileBytesNeeded)
			return nullptr;
	}

	object *Object = GetObject(Client, Event->ObjectId);

	string Format = Event->Method->Format;
	for (usize I = 1, CI = 0, WI = 0; I < Format.Length; I++) {
		char C		  = Format.Text[I];
		bool Nullable = I < Format.Length - 1 && Format.Text[I + 1] == '?';
		if (Nullable) I++;
		switch (C) {
			case 'i': WI++; break;
			case 'u': WI++; break;
			case 'r': WI++; break;
			case 'f': break;
			case 's':
				usize StringLength = Words[WI++];
				WI += ALIGN_UP(StringLength, sizeof(wl_uint)) / sizeof(wl_uint);
				break;
			case 'a':
				usize ArraySize = Words[WI++];
				WI += ALIGN_UP(ArraySize, sizeof(wl_uint)) / sizeof(wl_uint);
				break;
			case 'n':
				const wl_interface *Interface =
					Event->Method->Constructors[CI++];
				u32 Version = 0;
				if (!Interface) {
					usize  NameLength = Words[WI++];
					string Name =
						CLEString(&Words[WI], NameLength, STRING_ENCODING_UTF8);
					Interface = FindInterface(Client, Name);
					WI +=
						ALIGN_UP(NameLength, sizeof(wl_uint)) / sizeof(wl_uint);
					Version = Words[WI++];

					if (!Interface) {
						ClientError(
							Client,
							WL_CLIENT_ERROR_UNREGISTERED_INTERFACE,
							"unregistered interface %s was requested by an "
							"anonymous event constructor",
							Name
						);
						Words[WI] = 0;
						break;
					}
				}

				u32 NewId = Words[WI++];
				CreateChildObject(
					Object ? Object : &Client->Display->Object,
					Interface,
					Version,
					NewId
				);
				object *NewObject = AcquireObject(Client, NewId, nullptr);
				Assert(NewObject);
				break;
			case 'o':
				u32 ObjectId = Words[WI++];
				if (ObjectId && !AcquireObject(Client, ObjectId, nullptr))
					Words[WI - 1] = 0;
				break;
			case 'd':
				u32 DestroyedId = Words[WI++];
				if (DestroyedId && !AcquireObject(Client, DestroyedId, nullptr))
					Words[WI - 1] = 0;
				break;
			default: Assert(false);
		}
	}

	Client->PartialEvent = nullptr;
	return Event;
}

#if defined(_X64)

static usize
GetCallHandlerStackSize(event *Event)
{
	usize RegsSize	= 6 * sizeof(usize);
	usize StackSize = RegsSize;

	string Format = Event->Method->Format;
	for (usize I = 0, RO = 0; I < Format.Length; I++) {
		char C = Format.Text[I];
		if (I < Format.Length - 1 && Format.Text[I + 1] == '?') I++;

		usize ArgSize = ALIGN_UP(GetArgSize(C), sizeof(usize));
		if (ArgSize <= 2 * sizeof(usize) && ArgSize + RO <= RegsSize)
			RO += ArgSize;
		else StackSize += ArgSize;
	}

	return ALIGN_UP(StackSize, sizeof(usize)) | sizeof(usize);
}

used void
FillCallHandlerStack(client *Client, event *Event, void *Stack)
{
	usize RegsSize = 6 * sizeof(usize);

	string Format = Event->Method->Format;
	for (
		usize I = 0, CI = 0, WI = 0, FI = 0, RO = 0, SO = RegsSize;
		I < Format.Length;
		I++
	)
	{
		char C = Format.Text[I];
		if (I < Format.Length - 1 && Format.Text[I + 1] == '?') I++;

		usize  ArgSize = ALIGN_UP(GetArgSize(C), sizeof(usize));
		usize *Data;
		if (ArgSize <= 2 * sizeof(usize) && ArgSize + RO <= RegsSize) {
			Data  = (usize *) ((u08 *) Stack + RO);
			RO	 += ArgSize;
		} else {
			Data  = (usize *) ((u08 *) Stack + SO);
			SO	 += ArgSize;
		}

		GetArgData(Client, Event, &CI, &WI, &FI, C, Data);
	}
}

extern void
CallHandler(client *Client, event *Event, usize StackSize, const void *Handler);

__asm__(
	".pushsection .text					\n"
	".global CallHandler				\n"
	".hidden CallHandler				\n"
	".type CallHandler, @function		\n"
	"CallHandler:						\n"
	"	push rbp						\n"
	"	mov  rbp, rsp					\n"
	"	push rcx						\n"
	"	sub  rsp, rdx					\n"
	"	mov  rdx, rsp					\n"
	"	call FillCallHandlerStack		\n"
	"	pop  rdi						\n"
	"	pop  rsi						\n"
	"	pop  rdx						\n"
	"	pop  rcx						\n"
	"	pop  r8							\n"
	"	pop  r9							\n"
	"	call [rbp - 8]					\n"
	"	leave							\n"
	"	ret								\n"
	".size CallHandler, . - CallHandler	\n"
	".popsection						\n"
);

#endif

static event *
PopEvent(queue *Queue)
{
	Platform_LockMutex(&Queue->EventLock);
	event *Event = Queue->Next;
	if (Event) {
		Queue->Next = Event->Next;
		if (Event == Queue->Last) Queue->Last = nullptr;
	}
	Platform_UnlockMutex(&Queue->EventLock);
	return Event;
}

static void
DispatchEvent(client *Client, event *Event)
{
	Assert(Client);
	Assert(Event);

	const void *Handler = nullptr;
	if (Event->ObjectId) {
		object *Object = GetObject(Client, Event->ObjectId);
		if (Object && IsConnected(Client))
			Handler = AtomicFetch(&Object->Wl.Events[Event->Opcode]);

		if (Event->ObjectId == MIN_CLIENT_OBJECT_ID) {
			switch (Event->Opcode) {
				case 0 : Disconnect(Client); break;
				case 1 : FreeObjectId(Client, Event->Data[0]); break;
				default: Assert(false);
			}
		}

		if (Handler) {
			usize StackSize = GetCallHandlerStackSize(Event);
			CallHandler(Client, Event, StackSize, Handler);
		}
	}

	DestroyEvent(Client, Event, true, Handler);
}

bool
NextEvent(queue *Queue, timeout Timeout)
{
	client *Client = Queue->Client;

	while (true) {
		u32 InRef = AtomicFetch(&Client->InSerial);

		if (AtomicFetch(&Queue->Ref) & 1) return false;

		event *Event = PopEvent(Queue);
		if (Event) {
			DispatchEvent(Client, Event);
			return true;
		}

		if (!IsConnected(Client)) return false;

		sys_timespec Remaining;
		if (Timeout.Milli > 0 && !TimeoutRemainingTimespec(Timeout, &Remaining))
			return false;

		if (InRef & 1) {
			if (!Timeout.Milli) return false;

			s32 Result = Sys_Futex(
				&Queue->Client->InSerial,
				SYS_FUTEX_WAIT | SYS_FUTEX_PRIVATE_FLAG,
				InRef,
				Timeout.Milli > 0 ? &Remaining : nullptr,
				nullptr,
				0
			);

			Assert(
				Result == 0
				|| Result == -SYS_ETIMEDOUT
				|| Result == -SYS_EINTR
				|| Result == -SYS_EAGAIN
			);
			continue;
		}

		while (true) {
			bool Success = AtomicCompareExchange(
				&Client->InSerial,
				&InRef,
				InRef | 1,
				ATOMIC_FENCE_FETCH
			);
			if (!Success) {
				if (InRef & 1) break;
				continue;
			}

			event *Event = PopEvent(Queue);
			while (!Event && (Event = PollInternal(Client, Timeout))) {
				event  *Queued = nullptr;
				object *Object = GetObject(Client, Event->ObjectId);
				if (Object) {
					queue *Target = ToQueue(AtomicFetch(&Object->Wl.Queue));

					// TODO: How can I prevent this from being destroyed
					// before acquisition? Is this a problem elsewhere?
					AcquireQueue(Target);
					Platform_LockMutex(&Target->EventLock);
					if (!(AtomicFetch(&Target->Ref, ATOMIC_FENCE_NONE) & 1)) {
						if (Target->Next) Target->Last->Next = Event;
						else Target->Next = Event;
						Target->Last = Event;
						Queued		 = Event;
					}
					Platform_UnlockMutex(&Target->EventLock);
					ReleaseQueue(Target, false);
				}

				if (Queued) {
					Event = PopEvent(Queue);
					if (!Event) WakeReaders(Client);
				} else {
					DestroyEvent(Client, Event, false, false);
					Event = nullptr;
				}
			}

			AtomicAddFetch(&Client->InSerial, 1, ATOMIC_FENCE_STORE);
			s32 Result = Sys_Futex(
				&Client->InSerial,
				SYS_FUTEX_WAKE | SYS_FUTEX_PRIVATE_FLAG,
				S32_MAX,
				nullptr,
				nullptr,
				0
			);
			Assert(Result >= 0);

			if (Event) {
				DispatchEvent(Client, Event);
				return true;
			}

			if (!Timeout.Milli) return false;
			break;
		}
	}
}
