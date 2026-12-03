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

#define MIN_CLIENT_OBJECT_ID 1
#define MIN_SERVER_OBJECT_ID 0xFF000000

// The first 25 chunks (32 - (8 - 1)) store client object refs, and
// increase in capacity: 2^8, 2^8, 2^9, 2^10, ..., 2^30, (2^31 - 2^24). The
// following 17 chunks store server object refs, and go as follows: 2^8,
// 2^8, 2^9, ..., 2^22, 2^23.
#define INITIAL_OBJECT_CAPACITY_EXP 8
#define CLIENT_CHUNK_COUNT			(32 - (INITIAL_OBJECT_CAPACITY_EXP - 1))
#define SERVER_CHUNK_COUNT			(24 - (INITIAL_OBJECT_CAPACITY_EXP - 1))

struct object;
struct object_id_range;

typedef struct connection {
	heap		*Heap;
	mutex_handle Lock;

	wl_display	   *Display;
	wl_event_queue *EventQueue;

	_Atomic usize
		*_Atomic ObjectRefChunks[CLIENT_CHUNK_COUNT + SERVER_CHUNK_COUNT];

	struct object_id_range *FreeIds;
} connection;

b08 IsConnected(const connection *Connection);

void DestroyConnection(connection *Connection);
