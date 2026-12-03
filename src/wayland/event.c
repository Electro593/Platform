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

#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>

wl_event_queue *
CreateEventQueue(connection *Connection)
{
	Assert(Connection);
	wl_event_queue *WlEventQueue =
		Heap_AllocateA(Connection->Heap, sizeof(wl_event_queue));
	*WlEventQueue = (wl_event_queue){
		.Connection = Connection,
		.RefCount	= 1,
	};
	return WlEventQueue;
}

void
AcquireEventQueue(wl_event_queue *WlEventQueue)
{
	Assert(WlEventQueue);
	AtomicFetchAdd(&WlEventQueue->RefCount, 1, ATOMIC_FENCE_NONE);
}

void
ReleaseEventQueue(wl_event_queue *WlEventQueue)
{
	Assert(WlEventQueue);
	usize RefCount =
		AtomicSubFetch(&WlEventQueue->RefCount, 1, ATOMIC_FENCE_STORE);
	Assert(RefCount);
}

void
DestroyEventQueue(wl_event_queue *WlEventQueue)
{
	if (!WlEventQueue) return;
	if (WlEventQueue->Destroyed) return;
	WlEventQueue->Destroyed = TRUE;

	u32 RefCount =
		AtomicSubFetch(&WlEventQueue->RefCount, 1, ATOMIC_FENCE_STORE);

	if (RefCount > 0) {
		ConnectionError(
			WlEventQueue->Connection,
			"Cannot destroy event queue: %d objects still reference it.",
			RefCount
		);
	} else {
		AtomicFence(ATOMIC_FENCE_LOAD);
		Heap_FreeA(WlEventQueue);
	}
}
