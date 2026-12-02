/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "protocol/wire.h"

#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>

#define INITIAL_OBJECT_CAPACITY_EXP 8

struct object;
struct object_id_range;

typedef struct connection {
	heap		*Heap;
	mutex_handle Lock;

	wl_display	   *Display;
	wl_event_queue *EventQueue;

	_Atomic usize *_Atomic ObjectRefChunks[33 - INITIAL_OBJECT_CAPACITY_EXP];

	struct object_id_range *FreeIds;
} connection;

b08 IsConnected(const connection *Connection);
