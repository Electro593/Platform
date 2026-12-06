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

#include <platform/linux/linux.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <wayland.h>

#define MAX_OUT_DATA_SIZE		4096
#define MAX_DIRECT_MESSAGE_SIZE U16_MAX
#define MAX_OUT_FILES_SIZE                                     \
	ALIGN_UP(                                                  \
		sizeof(sys_cmsghdr) + SYS_SCM_MAX_FD * sizeof(sys_fd), \
		sizeof(usize)                                          \
	)

typedef struct connection {
	usize HeapSize;
	heap *Heap;

	atomic sys_fd Socket;

	mutex_handle			IdLock;
	struct object_id_range *FreeIds;
	wl_event_queue		   *EventQueue;
	wl_display			   *Display;
	atomic object_ref
		* atomic ObjectRefChunks[CLIENT_CHUNK_COUNT + SERVER_CHUNK_COUNT];

	mutex_handle OutLock;
	u16			 OutDataSize;
	u08			 OutData[MAX_OUT_DATA_SIZE];
	u08			 OutFilesData[MAX_OUT_FILES_SIZE];

	mutex_handle RequestLock;
	bool		 BuildingRequest;
	bool		 DirectRequest;
	bool		 RequestTooLarge;
	u16			 RequestDataCursor;
	u16			 RequestFilesCursor;
	void		*DirectRequestData;
} connection;

connection *CreateConnection(void);
bool		IsConnected(const connection *Connection);
void		DestroyConnection(connection *Connection);

// TODO: These can call the user's error handler
// TODO: Custom format attribute plugin to handle %s
// TODO: Errors should disconnect
void ConnectionError(connection *Connection, const char *Format, ...);
void ObjectError(const object *Object, const char *Format, ...);
void RequestError(
	const object			  *Object,
	const wl_interface_method *Method,
	const char				  *Format,
	...
);
void RequestArgError(
	const object			  *Object,
	const wl_interface_method *Method,
	usize					   Index,
	const char				  *Format,
	...
);

void BeginRequest(connection *Connection);
bool WriteWord(connection *Connection, wl_uint Word);
bool WriteWords(connection *Connection, usize Size, void *Data);
bool WriteFile(connection *Connection, wl_file File);
bool EndRequest(connection *Connection);
