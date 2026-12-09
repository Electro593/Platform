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
{ return This && NextEvent(ToQueue(This), Timeout); }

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
	client					  *Client,
	event					  *Event,
	const wl_interface_method *Method,
	usize					  *CI,
	usize					  *WI,
	usize					  *FI,
	char					   C,
	void					  *DataOut
)
{
	switch (C) {
		case 'i':
			wl_int Int = Event->Words[(*WI)++];
			if (DataOut) *(wl_int *) DataOut = Int;
			break;
		case 'u':
			wl_uint Uint = Event->Words[(*WI)++];
			if (DataOut) *(wl_uint *) DataOut = Uint;
			break;
		case 'r':
			wl_fixed Fixed = Event->Words[(*WI)++];
			if (DataOut) *(wl_fixed *) DataOut = Fixed;
			break;
		case 'f':
			wl_file File = Event->Files[(*FI)++];
			if (DataOut) *(wl_file *) DataOut = File;
			break;
		case 's':
			usize StringLength = Event->Words[(*WI)++];
			void *StringText   = &Event->Words[*WI];
			*WI += ALIGN_UP(StringLength, sizeof(wl_uint)) / sizeof(wl_uint);
			if (DataOut)
				*(wl_string *) DataOut = CLEString(
					StringText,
					StringLength - 1,
					STRING_ENCODING_UTF8
				);
			break;
		case 'a':
			usize ArraySize = Event->Words[(*WI)++];
			void *ArrayData = &Event->Words[*WI];
			*WI += ALIGN_UP(ArraySize, sizeof(wl_uint)) / sizeof(wl_uint);
			if (DataOut) *(wl_array *) DataOut = WlArray(ArraySize, ArrayData);
			break;
		case 'n':
			const wl_interface *Interface = Method->Constructors[(*CI)++];
			if (!Interface) {
				usize NameLength = Event->Words[(*WI)++];
				*WI += ALIGN_UP(NameLength, sizeof(wl_uint)) / sizeof(wl_uint);
				(*WI)++;
			}
			u32 NewId = Event->Words[(*WI)++];
			if (DataOut)
				*(wl_object **) DataOut = &GetObject(Client, NewId)->Wl;
			break;
		case 'o':
			u32 ObjectId = Event->Words[(*WI)++];
			if (DataOut) {
				object *Object			= GetObject(Client, ObjectId);
				*(wl_object **) DataOut = Object ? &Object->Wl : nullptr;
			}
			break;
		case 'd':
			u32 DestroyedId = Event->Words[(*WI)++];
			if (DataOut) {
				object *Object			= GetObject(Client, DestroyedId);
				*(wl_object **) DataOut = Object ? &Object->Wl : nullptr;
			}
			break;
		default: Assert(false);
	}
}

static void
DestroyEvent(client *Client, event *Event, bool Dispatched, bool Handled)
{
	const wl_interface_method *Method =
		&Event->Object->Wl.Interface->Events[Event->Opcode];

	for (usize I = 0, CI = 0, WI = 0, FI = 0; I < Method->Format.Length; I++) {
		char C = Method->Format.Text[I];
		if (I < Method->Format.Length - 1 && Method->Format.Text[I + 1] == '?')
			I++;

		switch (C) {
			case 'i': WI++; break;
			case 'u': WI++; break;
			case 'r': WI++; break;
			case 'f':
				if (!Handled) Sys_Close(Event->Files[FI++]);
				break;
			case 's':
				usize StringLength = Event->Words[WI++];
				WI += ALIGN_UP(StringLength, sizeof(wl_uint)) / sizeof(wl_uint);
				break;
			case 'a':
				usize ArraySize = Event->Words[WI++];
				WI += ALIGN_UP(ArraySize, sizeof(wl_uint)) / sizeof(wl_uint);
				break;
			case 'n':
				const wl_interface *Interface = Method->Constructors[CI++];
				if (!Interface) {
					usize NameLength = Event->Words[WI++];
					WI +=
						ALIGN_UP(NameLength, sizeof(wl_uint)) / sizeof(wl_uint);
					WI++;
				}
				u32 NewId = Event->Words[WI++];
				if (!Handled) ReleaseObject(Client, NewId, true);
				ReleaseObject(Client, NewId, false);
				break;
			case 'o':
				u32 ObjectId = Event->Words[WI++];
				if (ObjectId) ReleaseObject(Client, ObjectId, false);
				break;
			case 'd':
				u32 DestroyedId = Event->Words[WI++];
				if (DestroyedId) {
					if (Dispatched) ReleaseObject(Client, DestroyedId, true);
					ReleaseObject(Client, DestroyedId, false);
				}
				break;
			default: Assert(false);
		}

		if (WI == 1) WI++;
	}

	Heap_FreeA(Event->Words);
	Heap_FreeA(Event->Files);
	Heap_FreeA(Event);
}

queue *
CreateQueue(client *Client)
{
	Assert(Client);
	queue QueueDefn = {
		.Client = Client,
		.Ref	= 1 << 1 | 1,
		.Wl		= {WlQueueNext, WlQueueDestroy}
	};

	queue *Queue = Heap_AllocateA(Client->Heap, sizeof(QueueDefn));
	Mem_Cpy(Queue, &QueueDefn, sizeof(QueueDefn));

	Platform_CreateMutex(&Queue->EventLock);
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

	u32 Ref = AtomicLoad(&Queue->Ref, ATOMIC_FENCE_NONE);
	while (true) {
		u32	 RefCount  = Ref >> 1;
		bool Destroyed = Ref & 1;
		Assert(RefCount);

		if (RefCount == (U32_MAX >> 1)) {
			QueueError(
				Queue,
				WL_CLIENT_ERROR_TOO_MANY_REFS,
				"queue cannot have more than %u linked objects",
				U32_MAX >> 1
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

	u32 Ref = AtomicLoad(&Queue->Ref, ATOMIC_FENCE_NONE);
	while (true) {
		u32	 RefCount  = Ref >> 1;
		bool Destroyed = Ref & 1;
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
				ATOMIC_FENCE_NONE
			);
		} else {
			Success =
				AtomicCompareExchange(&Queue->Ref, &Ref, 0, ATOMIC_FENCE_LOAD);
		}

		if (Success) {
			if (Destroy) {
				Platform_LockMutex(&Queue->EventLock);
				while (Queue->Next) {
					event *Event = Queue->Next;
					Queue->Next	 = Event->Next;
					DestroyEvent(Queue->Client, Event, false, false);
				}
				Platform_UnlockMutex(&Queue->EventLock);
				Destroy = false;
				continue;
			}

			if (!RefCount) {
				Assert(Destroyed);
				Platform_DestroyMutex(&Queue->EventLock);
				Heap_FreeA(Queue);
			}
			return;
		}
	}
}

#if defined(_X64)

static void
CallHandler(
	client					  *Client,
	event					  *Event,
	const wl_interface_method *Method,
	const void				  *Handler
)
{
	Stack_Push();

	usize StackSize = 0;
	usize Registers[6];

	for (usize I = 0, RO = 0; I < Method->Format.Length; I++) {
		char C = Method->Format.Text[I];
		if (I < Method->Format.Length - 1 && Method->Format.Text[I + 1] == '?')
			I++;

		usize ArgSize = ALIGN_UP(GetArgSize(C), sizeof(usize));
		if (ArgSize <= sizeof(Registers) - RO) RO += ArgSize;
		else StackSize += ArgSize;
	}

	if (StackSize % (2 * sizeof(usize)) == 0) StackSize += sizeof(usize);

	usize *Stack = Stack_Allocate(StackSize);

	for (
		usize I = 1, CI = 0, WI = 0, FI = 0, RO = 0, SO = 0;
		I < Method->Format.Length;
		I++
	)
	{
		char C = Method->Format.Text[I];
		if (I < Method->Format.Length - 1 && Method->Format.Text[I + 1] == '?')
			I++;

		usize  ArgSize = ALIGN_UP(GetArgSize(C), sizeof(usize));
		usize *Data;
		if (ArgSize <= sizeof(Registers) - RO) {
			Data  = (usize *) ((u08 *) Registers + RO);
			RO	 += ArgSize;
		} else {
			Data  = (usize *) ((u08 *) Stack + SO);
			SO	 += ArgSize;
		}

		GetArgData(Client, Event, Method, &CI, &WI, &FI, C, Data);
	}

	// TODO: Is it worth removing the alloc and movsq?
	__asm__ volatile(
		"push %%rbx				\n"
		"mov %%rcx, %%rbx		\n"
		"sub %%rcx, %%rsp		\n"
		"shr $3, %%rcx			\n"
		"mov %%rsp, %%rdi		\n"
		"rep movsq				\n"
		"mov 0(%%rdx), %%rdi	\n"
		"mov 8(%%rdx), %%rsi	\n"
		"mov 24(%%rdx), %%rcx	\n"
		"mov 32(%%rdx), %%r8	\n"
		"mov 40(%%rdx), %%r9	\n"
		"mov 16(%%rdx), %%rdx	\n"
		"call *%%rax			\n"
		"add %%rbx, %%rsp		\n"
		"pop %%rbx				\n"
		:
		: "a"(Handler), "c"(StackSize), "d"(Registers), "S"(Stack)
	);

	Stack_Pop();
}
#endif

static void
DispatchEvent(client *Client, event *Event)
{
	Assert(Client);
	Assert(Event);

	const void *Handler =
		AtomicLoad(&Event->Object->Wl.Events[Event->Opcode], ATOMIC_FENCE_NONE);

	const wl_interface_method *Method =
		&Event->Object->Wl.Interface->Events[Event->Opcode];

	bool IsDestroyed = !GetObject(Client, Event->Object->Wl.Id);
	if (!IsDestroyed && Handler) CallHandler(Client, Event, Method, Handler);

	DestroyEvent(Client, Event, true, Handler);
}

bool
NextEvent(queue *Queue, s32 Timeout)
{
	Platform_LockMutex(&Queue->EventLock);
	event *Event = Queue->Next;
	if (Queue->Next) {
		Queue->Next = Event->Next;
		if (Event == Queue->Last) Queue->Last = nullptr;
	} else {
		// TODO
	}
	Platform_UnlockMutex(&Queue->EventLock);

	if (!Event) return true;

	DispatchEvent(Queue->Client, Event);
	return true;
}
