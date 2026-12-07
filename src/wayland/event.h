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
#include <wayland.h>

typedef struct client client;

typedef struct event {
	struct event *Next;

	object *Object;
	u16		Opcode;

	u16 WordCount;
	u16 FileCount;

	wl_uint *Words;
	wl_file *Files;
} event;

typedef struct queue {
	client * const Client;

	atomic u32 RefCount;

	mutex_handle EventLock;
	event		*Next;
	event		*Last;

	wl_queue Wl;
} queue;

queue *ToQueue(wl_queue *WlQueue);

queue *CreateQueue(client *Client);
void   AcquireQueue(queue *Queue);
void   ReleaseQueue(queue *Queue);
void   DestroyQueue(queue *Queue);

bool NextEvent(queue *Queue, s32 Timeout);
