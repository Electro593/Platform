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
#include "timeout.h"

#include <platform/shared.h>
#include <shared.h>
#include <wayland.h>

typedef struct client client;

typedef struct event {
	struct event *Next;

	const wl_interface_method *Method;

	u32 ObjectId;
	u16 Opcode;
	u16 WordCount;

	usize FileCount;

	wl_uint Data[];
} event;

typedef struct queue {
	client * const Client;

	atomic usize Ref;

	mutex_handle EventLock;
	event		*Next;
	event		*Last;

	wl_queue Wl;
} queue;

queue *ToQueue(wl_queue *WlQueue);

queue *CreateQueue(client *Client);
void   AcquireQueue(queue *Queue);
void   ReleaseQueue(queue *Queue, bool Destroy);

event *ReadEvent(client *Client);
bool   NextEvent(queue *Queue, timeout Timeout);
