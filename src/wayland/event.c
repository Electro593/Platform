/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <platform/platform.h>
#include "wayland/event.h"
#include "wayland/protocol/wire.h"

void
LinkEventQueue(wl_event_queue **Reference, wl_event_queue *WlEventQueue)
{
	Assert(Reference);
	Assert(WlEventQueue);
	WlEventQueue->ReferenceCount++;
	*Reference = WlEventQueue;
}

void
UnlinkEventQueue(wl_event_queue **Reference)
{
	Assert(Reference);
	(*Reference)->ReferenceCount--;
	*Reference = NULL;
}
