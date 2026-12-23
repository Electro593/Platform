/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "queue.h"

#include "client.h"
#include "debug.h"
#include "event.h"
#include "object.h"
#include "timeout.h"

#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/string.h>
#include <wayland/protocol/core.h>
#include <wayland/wire.h>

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
HandleSyncDone(wl_callback * nonnull This, unused wl_uint Data)
{
	bool *Done = This->UserData;
	*Done	   = true;
}

static bool
WlQueueSync(wl_queue *This, s32 Timeout)
{
	if (!This) return false;
	queue *Queue = ToQueue(This);

	wl_display *Display = (void *) &Queue->Client->Display->Object.Wl;
	wl_display *Shim	= Display->CreateShim(Display);
	if (!Shim) return false;
	Shim->LinkQueue(Shim, This);

	wl_callback *WlCallback = Shim->Do->Sync(Shim);
	if (!WlCallback) {
		Shim->Free(Shim);
		return false;
	}

	bool Done			 = false;
	WlCallback->UserData = &Done;
	AtomicStore(&WlCallback->On->Done, HandleSyncDone);

	timeout Start = StartTimeout(Timeout);
	if (Flush(Queue->Client, Start))
		while (!Done && IsConnected(Queue->Client) && NextEvent(Queue, Start));

	if (!Done) WlCallback->Free(WlCallback);
	Shim->Free(Shim);
	return Done;
}

static void
WlQueueMerge(wl_queue *This, wl_queue *Dest)
{
	if (!This) return;
	MergeQueues(ToQueue(This), Dest ? ToQueue(Dest) : nullptr);
}

static void
WlQueueFree(wl_queue *This)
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
		.Wl		= {WlQueueNext, WlQueueSync, WlQueueMerge, WlQueueFree}
	};

	queue *Queue = Heap_AllocateA(Client->Heap, sizeof(QueueDefn));
	if (!Queue) {
		ClientError(
			Client,
			WL_CLIENT_ERROR_NO_MEMORY,
			"failed to allocate %zu bytes for queue",
			sizeof(QueueDefn)
		);
		return Client->DefaultQueue;
	}
	Mem_Cpy(Queue, &QueueDefn, sizeof(QueueDefn));

	Platform_CreateMutex(&Queue->EventLock);
	AtomicFetchAdd(&Client->QueueCount, 1, ATOMIC_FENCE_NONE);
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
					DebugEvent(Client, WL_DEBUG_EVENT_DROPPED_BY_QUEUE, Event);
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
				queue *Redirect =
					AtomicFetch(&Queue->Redirect, ATOMIC_FENCE_NONE);
				Assert(Redirect != Queue);
				if (Redirect) ReleaseQueue(Redirect, false);
				Platform_DestroyMutex(&Queue->EventLock);
				Heap_FreeA(Queue);
				if (!AtomicSubFetch(&Client->QueueCount, 1)) FreeClient(Client);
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
	AcquireQueue(Queue);
	client *Client = Queue->Client;

	while (true) {
		u32 Serial = AtomicFetch(&Client->InSerial);

		if (AtomicFetch(&Queue->Ref) & 1) break;

		event *Event = PopEvent(Queue);
		if (Event) {
			HandleEvent(Client, Event);
			ReleaseQueue(Queue, false);
			return true;
		}

		if (!IsConnected(Client)) break;

		if (!TryLockIn(Client, &Serial)) {
			if (!WaitOnIn(Client, Serial, Timeout)) break;
			continue;
		}

		Event = PopEvent(Queue);
		while (!Event && (Event = PollInternal(Client, Timeout))) {
			event  *Queued = nullptr;
			queue  *Target = nullptr;
			object *Object = GetObject(Client, Event->ObjectId);
			if (Object) Target = AcquireObjectQueue(Object);
			if (Target) {
				queue *Dest = Target;
				while (true) {
					Platform_LockMutex(&Dest->EventLock);
					queue *Redirect =
						AtomicFetch(&Dest->Redirect, ATOMIC_FENCE_NONE);
					if (!Redirect) break;
					Platform_UnlockMutex(&Dest->EventLock);
					Dest = Redirect;
				}
				if (!(AtomicFetch(&Dest->Ref, ATOMIC_FENCE_NONE) & 1)) {
					if (Dest->Next) Dest->Last->Next = Event;
					else Dest->Next = Event;
					Dest->Last = Event;
					Queued	   = Event;
				}
				Platform_UnlockMutex(&Dest->EventLock);
				ReleaseQueue(Target, false);
			}

			if (Queued) {
				Event = PopEvent(Queue);
				if (!Event) WakeReaders(Client);
			} else {
				DebugEvent(
					Client,
					Target ? WL_DEBUG_EVENT_DROPPED_BY_QUEUE
						   : WL_DEBUG_EVENT_DROPPED_BY_OBJECT,
					Event
				);
				DestroyEvent(Client, Event, false, false);
				Event = nullptr;
			}
		}

		UnlockIn(Client);

		if (Event) {
			HandleEvent(Client, Event);
			ReleaseQueue(Queue, false);
			return true;
		}

		if (TimeoutExpired(Timeout)) break;
	}

	ReleaseQueue(Queue, false);
	return false;
}

void
MergeQueues(queue *Src, queue *Dest)
{
	if (!Dest) Dest = Src->Client->DefaultQueue;
	if (Src->Client != Dest->Client) {
		QueueError(
			Src,
			WL_CLIENT_ERROR_CROSSED_DISPLAYS,
			"cannot merge into the queue at %p because it belongs to a "
			"different display",
			&Dest->Wl
		);
		return;
	}

	while (true) {
		if (Src == Dest) return;

		if (Src < Dest) Platform_LockMutex(&Src->EventLock);
		Platform_LockMutex(&Dest->EventLock);
		if (Src > Dest) Platform_LockMutex(&Src->EventLock);

		queue *Redirect = AtomicFetch(&Dest->Redirect, ATOMIC_FENCE_NONE);
		if (!Redirect) break;

		Platform_UnlockMutex(&Src->EventLock);
		Platform_UnlockMutex(&Dest->EventLock);
		Dest = Redirect;
	}

	if (AtomicFetch(&Src->Ref, ATOMIC_FENCE_NONE) & 1) {
		Platform_UnlockMutex(&Src->EventLock);
		Platform_UnlockMutex(&Dest->EventLock);
		return;
	}

	if (Src->Next && !(AtomicFetch(&Dest->Ref, ATOMIC_FENCE_NONE) & 1)) {
		if (Dest->Last) Dest->Last->Next = Src->Next;
		else Dest->Next = Src->Next;
		Dest->Last = Src->Last;
		Src->Next  = nullptr;
		Src->Last  = nullptr;
	}

	AcquireQueue(Dest);
	AtomicStore(&Src->Redirect, Dest);

	Platform_UnlockMutex(&Src->EventLock);
	Platform_UnlockMutex(&Dest->EventLock);

	ReleaseQueue(Src, true);
	WakeReaders(Dest->Client);
}
