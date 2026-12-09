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
#include <wayland.h>

typedef struct client {
	usize HeapSize;
	heap *Heap;

	atomic sys_fd Socket;

	atomic u32 QueueCount;

	mutex_handle			IdLock;
	struct object_id_range *FreeIds;
	display_object		   *Display;
	atomic object_ref
		* atomic ObjectRefChunks[CLIENT_CHUNK_COUNT + SERVER_CHUNK_COUNT];

	// TODO: Make this a proper condition variable
	atomic u32 InRef;
	u16		   InWordStart;
	u16		   InFileStart;
	u16		   InWordCount;
	u16		   InFileCount;
	wl_uint	   InWords[1024];
	wl_file	   InFiles[SYS_SCM_MAX_FD];
	void	  *DirectIn;

	mutex_handle OutLock;
	u08			 OutData[4096];
	u16			 OutDataSize;
	union {
		sys_cmsghdr OutFiles;
		u08			OutFilesData[ALIGN_UP(
			sizeof(sys_cmsghdr) + SYS_SCM_MAX_FD * sizeof(sys_fd),
			sizeof(usize)
		)];
	};
} client;

void WakeReaders(client *Client);

bool IsConnected(const client *Client);
bool Disconnect(client *Client);

void ClientErrorV(const object *Object, u32 Code, string Format, va_list Args);

client *CreateClient(void);
void	DestroyClient(client *Client);

bool Flush(client *Client, s32 Timeout);

/// \pre Must be holding \ref client.OutLock.
bool FlushInternal(client *Client, void *Data);
