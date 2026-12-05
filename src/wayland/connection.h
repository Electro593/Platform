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

typedef usize message_ref;

typedef struct connection {
	heap *Heap;

	atomic sys_fd Socket;

	wl_display	   *Display;
	wl_event_queue *EventQueue;

	atomic object_ref
		* atomic ObjectRefChunks[CLIENT_CHUNK_COUNT + SERVER_CHUNK_COUNT];

	mutex_handle			IdLock;
	struct object_id_range *FreeIds;

	mutex_handle OutLock;

	u08 OutData[MAX_OUT_DATA_SIZE];
	u08 OutFilesData[MAX_OUT_FILES_SIZE];

	u16 MessageDataSize;
	u16 MessageFilesSize;
	u16 OutDataSize;

	bool  DirectRequest;
	bool  RequestTooLarge;
	void *DirectRequestData;
} connection;

bool IsConnected(const connection *Connection);

void DestroyConnection(connection *Connection);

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

bool BeginRequest(connection *Connection);
bool WriteWord(connection *Connection, wl_uint Word);
bool WriteWords(connection *Connection, usize Size, void *Data);
bool WriteFile(connection *Connection, wl_file File);
bool EndRequest(connection *Connection);
