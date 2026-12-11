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
#include "timeout.h"

#include <platform/linux/linux.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/string.h>
#include <wayland.h>

typedef struct client {
	usize DataSize;
	heap *Heap;
	usize BufferSize;

	atomic sys_fd Socket;

	atomic u32					RegisteredInterfaceCount;
	const wl_interface * const *RegisteredInterfaces;

	atomic usize QueueCount;

	mutex_handle			IdLock;
	struct object_id_range *FreeIds;
	display_object		   *Display;
	atomic object_ref
		* atomic ObjectRefChunks[CLIENT_CHUNK_COUNT + SERVER_CHUNK_COUNT];

	atomic u32 InSerial;
	usize	   InWordsBase;
	usize	   InFilesBase;
	usize	   InWordsSize;
	usize	   InFilesSize;
	u08		  *InWords;
	u08		  *InFiles;

	event *PartialEvent;
	usize  EventWordBytesNeeded;
	usize  EventFileBytesNeeded;

	mutex_handle OutLock;
	usize		 OutWordsBase;
	usize		 OutFilesBase;
	usize		 OutWordsSize;
	usize		 OutFilesSize;
	u08			*OutWords;
	u08			*OutFiles;
} client;

void WakeReaders(client *Client);

bool IsConnected(const client *Client);
bool Disconnect(client *Client);

void ClientErrorV(const object *Object, u32 Code, string Format, va_list Args);

client *CreateClient(void);
void	DestroyClient(client *Client);

void RegisterInterface(client *Client, const wl_interface *Interface);
const wl_interface *FindInterface(client *Client, string Name);

/// \pre Must be holding \ref client.InRef.
event *PollInternal(client *Client, timeout Timeout);

/// \pre Must be holding \ref client.OutLock.
s32	 FlushInternal(client *Client, timeout Timeout);
bool Flush(client *Client, timeout Timeout);
