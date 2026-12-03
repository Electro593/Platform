/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "connection.h"
#include "protocol/wire.h"

#include <shared.h>

typedef struct wl_event_queue {
	connection *Connection;

	_Atomic u32 RefCount;

	b08 Destroyed;
} wl_event_queue;

wl_event_queue *CreateEventQueue(connection *Connection);
void			AcquireEventQueue(wl_event_queue *WlEventQueue);
void			ReleaseEventQueue(wl_event_queue *WlEventQueue);

/// \warning Must not be called concurrently.
void DestroyEventQueue(wl_event_queue *EventQueue);
