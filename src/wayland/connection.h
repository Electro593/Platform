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
#include <wayland.h>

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
	u32			 OutWordCount;
	u32			 OutFileCount;
	wl_uint		*OutWords;
	sys_cmsghdr *OutFiles;
} connection;

typedef struct message {
	connection *Connection;

	u16		 WordIndex;
	u16		 WordCount;
	wl_uint *Words;

	u08		 FileIndex;
	u08		 FileCount;
	wl_file *Files;
} message;

bool IsConnected(const connection *Connection);

void DestroyConnection(connection *Connection);

// TODO: These can call the user's error handler
// TODO: Custom format attribute plugin to handle %s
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

bool BeginMessage(
	connection *Connection,
	usize		WordCount,
	usize		FileCount,
	message	   *MessageOut
);
void WriteWord(message *Message, wl_uint Word);
void WriteWords(message *Message, usize Size, void *Data);
void WriteFile(message *Message, wl_file File);
void AbortMessage(message *Message);
void CommitMessage(message *Message);
