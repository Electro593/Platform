/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "wayland/protocol/wire.h"

struct wl_event_queue {
	_Atomic u32 ReferenceCount;
};

void LinkEventQueue(wl_event_queue **Reference, wl_event_queue *WlEventQueue);
void UnlinkEventQueue(wl_event_queue **Reference);
