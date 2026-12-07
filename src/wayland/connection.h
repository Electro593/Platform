/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "event.h"
#include "object.h"

#include <platform/linux/linux.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <wayland.h>

typedef struct connection {
	usize HeapSize;
	heap *Heap;

	atomic sys_fd Socket;

	queue *Queue;

	mutex_handle			IdLock;
	struct object_id_range *FreeIds;
	display_object		   *Display;
	atomic object_ref
		* atomic ObjectRefChunks[CLIENT_CHUNK_COUNT + SERVER_CHUNK_COUNT];

	mutex_handle OutLock;
	mutex_handle RequestLock;
	u16			 OutDataSize;
	u08			 OutData[4096];
	u08			 OutFilesData[ALIGN_UP(
		sizeof(sys_cmsghdr) + SYS_SCM_MAX_FD * sizeof(sys_fd),
		sizeof(usize)
	)];
} connection;

bool IsConnected(const connection *Connection);
bool Disconnect(connection *Connection);

// TODO: Make these const char * restrict
// TODO: These can call the user's error handler
// TODO: Custom format attribute plugin to handle %s
void ConnectionError(
	connection	   *Connection,
	wl_client_error Error,
	char		   *Format,
	...
);
void ObjectError(const object *Object, wl_client_error Code, char *Format, ...);
void
ObjectWarning(const object *Object, wl_client_warning Code, char *Format, ...);
void RequestError(
	const object			  *Object,
	const wl_interface_method *Method,
	wl_client_error			   Code,
	char					  *Format,
	...
);
void RequestArgError(
	const object			  *Object,
	const wl_interface_method *Method,
	usize					   ArgIndex,
	wl_client_error			   Code,
	char					  *Format,
	...
);

connection *CreateConnection(void);
void		DestroyConnection(connection *Connection);

bool FlushInternal(connection *Connection, void *Data);
