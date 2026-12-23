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
#include "queue.h"
#include "timeout.h"

#include <platform/linux.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/string.h>
#include <wayland/protocol/core.h>
#include <wayland/wire.h>

typedef struct client {
	usize DataSize;
	void *Data;

	heap *Heap;

	usize PageExp;
	usize BufferSize;

	atomic sys_fd Socket;
	sys_fd		  EventFd;

	atomic wl_client_error			ClientError;
	atomic wl_client_error_callback HandleError;

	atomic wl_debug_kind	 DebugMask;
	atomic wl_debug_callback HandleDebug;

	mutex_handle		 RegistrationLock;
	atomic usize		 RegisteredInterfaceCount;
	const wl_interface **RegisteredInterfaces;

	mutex_handle QueueLock;
	atomic usize QueueCount;
	queue		*DefaultQueue;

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
	bool   BadEventBuffer;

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

void ClientErrorV(
	client		   *Client,
	const object   *Object,
	wl_client_error Code,
	string			Format,
	va_list			Args
);
void ClientError(client *Client, wl_client_error Code, char *Format, ...);

bool TryLockIn(client *Client, u32 *Serial);
bool WaitOnIn(client *Client, u32 Serial, timeout Timeout);
void UnlockIn(client *Client);

client *CreateClient(heap *Heap, sys_fd SocketFd, string SocketName);
void	DestroyClient(client *Client);
void	FreeClient(client *Client);

void RegisterInterface(client *Client, const wl_interface *Interface);
const wl_interface *FindInterface(client *Client, string Name);

/// \pre Must be holding \ref client.InRef.
event *PollInternal(client *Client, timeout Timeout);

/// \pre Must be holding \ref client.OutLock.
s32	 FlushInternal(client *Client, timeout Timeout);
bool Flush(client *Client, timeout Timeout);
