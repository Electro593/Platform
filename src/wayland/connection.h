/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "object.h"
#include "protocol/wire.h"

#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>

typedef struct connection {
	heap		*Heap;
	mutex_handle Lock;

	wl_display	   *Display;
	wl_event_queue *EventQueue;

	atomic object_ref
		* atomic ObjectRefChunks[CLIENT_CHUNK_COUNT + SERVER_CHUNK_COUNT];

	struct object_id_range *FreeIds;
} connection;

bool IsConnected(const connection *Connection);

bool DestroyConnection(connection *Connection);
