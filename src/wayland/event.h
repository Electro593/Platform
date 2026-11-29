/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "shared.h"
#include "platform/shared.h"
#include "wayland/protocol/wire.h"

struct wl_event_queue {
	mutex_handle Lock;

	u32 ReferenceCount;
};

void LinkEventQueue(wl_event_queue **Reference, wl_event_queue *WlEventQueue);
