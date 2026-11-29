/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "util/memory.h"
#include "wayland/object.h"

typedef struct connection {
	heap *Heap;

	connection_objects Objects;
} connection;

b08 IsConnected(connection *Connection);

heap *ConnectionHeap(connection *Connection);

connection_objects *ConnectionObjects(connection *Connection);
