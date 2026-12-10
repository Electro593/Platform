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
#include <util/intrin.h>
#include <util/memory.h>
#include <util/string.h>

typedef struct client {
	usize DataSize;
	heap *Heap;
	u16	  BufferSize;

	atomic sys_fd Socket;

	atomic u32 QueueCount;

	mutex_handle			IdLock;
	struct object_id_range *FreeIds;
	display_object		   *Display;
	atomic object_ref
		* atomic ObjectRefChunks[CLIENT_CHUNK_COUNT + SERVER_CHUNK_COUNT];

	// TODO: Make this a proper condition variable
	atomic u32 InRef;
	u16		   InWordsBase;
	u16		   InFilesBase;
	u16		   InWordsSize;
	u16		   InFilesSize;
	u08		  *InWords;
	u08		  *InFiles;

	mutex_handle OutLock;
	u16			 OutWordsBase;
	u16			 OutFilesBase;
	u16			 OutWordsSize;
	u16			 OutFilesSize;
	u08			*OutWords;
	u08			*OutFiles;
} client;

void WakeReaders(client *Client);

bool IsConnected(const client *Client);
bool Disconnect(client *Client);

void ClientErrorV(const object *Object, u32 Code, string Format, va_list Args);

client *CreateClient(void);
void	DestroyClient(client *Client);

/// \pre Must be holding \ref client.OutLock.
s32 FlushInternal(client *Client, s32);

bool Flush(client *Client, s32 Timeout);
