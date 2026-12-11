/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "queue.h"

#include "client.h"
#include "event.h"
#include "object.h"
#include "timeout.h"

#include <platform/linux/linux.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <util/string.h>
#include <wayland.h>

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

static void
QueueError(queue *Queue, wl_client_error Code, char *Format, ...)
{
	Assert(Queue);
	va_list Args;
	VA_Start(Args, Format);
	Stack_Push();
	ClientErrorV(
		Queue->Client,
		&Queue->Client->Display->Object,
		Code,
		FStringL("in queue at %p: %s", &Queue->Wl, CString(Format)),
		Args
	);
	Stack_Pop();
	VA_End(Args);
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
		wl_queue *WlQueue =
			AtomicFetch(&Client->Display->Object.Wl.Queue, ATOMIC_FENCE_NONE);
		if (!WlQueue) return nullptr;
		Queue = WlQueue ? ToQueue(WlQueue) : nullptr;
		AcquireQueue(Queue);
		return Queue;
	}
	Mem_Cpy(Queue, &QueueDefn, sizeof(QueueDefn));

	Platform_CreateMutex(&Queue->EventLock);
	AtomicAddFetch(&Client->QueueCount, 1, ATOMIC_FENCE_NONE);
	return Queue;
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
				"queue cannot have more than %zu linked objects",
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

bool
NextEvent(queue *Queue, timeout Timeout)
{
	client *Client = Queue->Client;

	while (true) {
		u32 InRef = AtomicFetch(&Client->InSerial);

		if (AtomicFetch(&Queue->Ref) & 1) return false;

		event *Event = PopEvent(Queue);
		if (Event) {
			HandleEvent(Client, Event);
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
				HandleEvent(Client, Event);
				return true;
			}

			if (!Timeout.Milli) return false;
			break;
		}
	}
}
