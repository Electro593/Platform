/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "event.h"

#include "protocol/wire.h"

#include <shared.h>
#include <util/memory.h>

wl_event_queue *
CreateEventQueue(connection *Connection)
{
	wl_event_queue *WlEventQueue =
		Heap_AllocateA(Connection->Heap, sizeof(wl_event_queue));
	WlEventQueue->RefCount	= 1;
	WlEventQueue->Destroyed = FALSE;
	return WlEventQueue;
}

void
AcquireEventQueue(wl_event_queue *WlEventQueue)
{
	Assert(WlEventQueue);
	Assert(!WlEventQueue->Destroyed);
	__atomic_fetch_add(&WlEventQueue->RefCount, 1, __ATOMIC_RELAXED);
}

void
ReleaseEventQueue(wl_event_queue *WlEventQueue)
{
	Assert(WlEventQueue);
	Assert(!WlEventQueue->Destroyed);
	if (!__atomic_sub_fetch(&WlEventQueue->RefCount, 1, __ATOMIC_RELEASE)) {
		__atomic_thread_fence(__ATOMIC_ACQUIRE);
		Heap_FreeA(WlEventQueue);
	}
}

void
DestroyEventQueue(wl_event_queue *EventQueue)
{
	if (EventQueue->Destroyed) return;
	EventQueue->Destroyed = TRUE;
	ReleaseEventQueue(EventQueue);
}
