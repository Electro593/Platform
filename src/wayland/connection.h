/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>

struct object;
struct object_id_range;

typedef struct connection {
	heap		*Heap;
	mutex_handle Lock;

	usize					ObjectsCapacity;
	struct object		  **Objects;
	struct object_id_range *FreeIds;
} connection;

b08 IsConnected(const connection *Connection);
