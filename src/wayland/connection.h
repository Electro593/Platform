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

#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <wayland.h>

typedef usize message_ref;

typedef struct connection {
	heap		*Heap;
	mutex_handle Lock;

	wl_display	   *Display;
	wl_event_queue *EventQueue;

	atomic object_ref
		* atomic ObjectRefChunks[CLIENT_CHUNK_COUNT + SERVER_CHUNK_COUNT];

	struct object_id_range *FreeIds;

	atomic message_ref SendCommitted;
	atomic message_ref SendReserved;
	usize			   SendWordsCount;
	usize			   SendFilesCount;
	wl_uint			  *SendWords;
	wl_file			  *SendFiles;
} connection;

typedef struct message {
	connection *Connection;
	usize		WordCount;
	usize		FileCount;
	bool		Direct;
} message;

bool IsConnected(const connection *Connection);

void Flush(connection *Connection);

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

bool ReserveMessage(
	connection *Connection,
	usize		WordCount,
	usize		FileCount,
	message	   *MessageOut
);
void WriteWord(message Message, wl_uint Word);
void WriteWords(message Message, usize Size, void *Data);
void WriteFile(message Message, wl_file File);
bool CommitMessage(message Message);

void DestroyConnection(connection *Connection);
