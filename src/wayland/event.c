/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "event.h"

#include "connection.h"
#include "protocol/wire.h"

#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>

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

	u32 RefCount = AtomicLoad(&WlEventQueue->RefCount, ATOMIC_FENCE_NONE);
	while (true) {
		Assert(RefCount);

		if (RefCount == U32_MAX) {
			ConnectionError(
				WlEventQueue->Connection,
				"Cannot acquire event queue: too many concurrent references "
				"(max %u).",
				U32_MAX
			);
			return;
		}

		bool Success = AtomicCompareExchange(
			&WlEventQueue->RefCount,
			&RefCount,
			RefCount + 1,
			ATOMIC_FENCE_NONE
		);
		if (Success) return;
	}
}

void
ReleaseEventQueue(wl_event_queue *WlEventQueue)
{
	Assert(WlEventQueue);

	u32 RefCount =
		AtomicSubFetch(&WlEventQueue->RefCount, 1, ATOMIC_FENCE_STORE);
	Assert(RefCount);
}

void
DestroyEventQueue(wl_event_queue *WlEventQueue)
{
	Assert(WlEventQueue);

	u32	 RefCount = 1;
	bool Success  = AtomicCompareExchangeStrong(
		&WlEventQueue->RefCount,
		&RefCount,
		0,
		ATOMIC_FENCE_LOAD
	);

	if (Success) {
		Heap_FreeA(WlEventQueue);
		return;
	}

	ConnectionError(
		WlEventQueue->Connection,
		"Cannot destroy event queue: %u objects still reference it.",
		RefCount - 1
	);
}
