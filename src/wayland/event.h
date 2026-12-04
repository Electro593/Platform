/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "connection.h"
#include "protocol/wire.h"

#include <shared.h>

typedef struct wl_event_queue {
	connection *Connection;

	atomic u32 RefCount;
} wl_event_queue;

wl_event_queue *CreateEventQueue(connection *Connection);

/// \warning Must not be called after \p EventQueue is destroyed.
void AcquireEventQueue(wl_event_queue *EventQueue);

/// \warning Must not be called after \p EventQueue is destroyed.
void ReleaseEventQueue(wl_event_queue *EventQueue);

/// \warning Must not be called after \p EventQueue is destroyed.
void DestroyEventQueue(wl_event_queue *EventQueue);
