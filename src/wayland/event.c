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

#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <wayland.h>

queue *
ToQueue(wl_queue *WlQueue)
{
	Assert(WlQueue);
	return (queue *) ((u08 *) WlQueue - OFFSET_OF(queue, Wl));
}

static void
WlQueueDestroy(wl_queue *This)
{
	if (This) DestroyQueue(ToQueue(This));
}

queue *
CreateEventQueue(connection *Connection)
{
	Assert(Connection);
	queue  QueueDefn = {{WlQueueDestroy}, Connection, 1};
	queue *Queue	 = Heap_AllocateA(Connection->Heap, sizeof(QueueDefn));
	Mem_Cpy(Queue, &QueueDefn, sizeof(QueueDefn));
	return Queue;
}

void
AcquireQueue(queue *Queue)
{
	Assert(Queue);

	u32 RefCount = AtomicLoad(&Queue->RefCount, ATOMIC_FENCE_NONE);
	while (true) {
		Assert(RefCount);

		if (RefCount == U32_MAX) {
			ConnectionError(
				Queue->Connection,
				WL_CLIENT_ERROR_TOO_MANY_QUEUE_LIKS,
				"the queue at %p cannot have more than %u linked objects",
				&Queue->Wl,
				U32_MAX
			);
			return;
		}

		bool Success = AtomicCompareExchange(
			&Queue->RefCount,
			&RefCount,
			RefCount + 1,
			ATOMIC_FENCE_NONE
		);
		if (Success) return;
	}
}

void
ReleaseQueue(queue *Queue)
{
	Assert(Queue);

	u32 RefCount = AtomicSubFetch(&Queue->RefCount, 1, ATOMIC_FENCE_STORE);
	Assert(RefCount);
}

void
DestroyQueue(queue *Queue)
{
	Assert(Queue);

	u32	 RefCount = 1;
	bool Success  = AtomicCompareExchangeStrong(
		&Queue->RefCount,
		&RefCount,
		0,
		ATOMIC_FENCE_LOAD
	);

	if (Success) {
		Heap_FreeA(Queue);
		return;
	}

	ConnectionError(
		Queue->Connection,
		WL_CLIENT_ERROR_DESTROYED_ACTIVE_QUEUE,
		"attempted to destroy the queue at %p while %u objects are still "
		"linked to it",
		&Queue->Wl,
		RefCount - 1
	);
}
