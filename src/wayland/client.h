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

typedef struct client {
	usize HeapSize;
	heap *Heap;

	atomic sys_fd Socket;

	queue *Queue;

	mutex_handle			IdLock;
	struct object_id_range *FreeIds;
	display_object		   *Display;
	atomic object_ref
		* atomic ObjectRefChunks[CLIENT_CHUNK_COUNT + SERVER_CHUNK_COUNT];

	mutex_handle InLock;
	u16			 InWordStart;
	u16			 InFileStart;
	u16			 InWordCount;
	u16			 InFileCount;
	wl_uint		 InWords[1024];
	wl_file		 InFiles[SYS_SCM_MAX_FD];
	void		*DirectIn;

	// TODO: I could simplify this by having a linked list of committed messages
	mutex_handle OutLock;
	u16			 OutDataSize;
	u08			 OutData[4096];
	u08			 OutFilesData[ALIGN_UP(
		sizeof(sys_cmsghdr) + SYS_SCM_MAX_FD * sizeof(sys_fd),
		sizeof(usize)
	)];
} client;

bool IsConnected(const client *Client);
bool Disconnect(client *Client);

// TODO: Make these const char * restrict
// TODO: Custom format attribute plugin to handle %s
void ConnectionError(client *Client, wl_client_error Error, char *Format, ...);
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

client *CreateConnection(void);
void	DestroyConnection(client *Client);

void Flush(client *Client, s32 Timeout);

/// \pre Must be holding \ref client.OutLock.
bool FlushInternal(client *Client, void *Data);
