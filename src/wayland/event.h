/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <shared.h>
#include <wayland.h>

typedef struct client client;

typedef struct event {
	wl_uint *Words;
} event;

typedef struct queue {
	wl_queue Wl;

	client * const Client;

	atomic u32 RefCount;
} queue;

queue *ToQueue(wl_queue *WlQueue);

bool NextEvent(queue *Queue, s32 Timeout);

queue *CreateQueue(client *Client);
void   AcquireQueue(queue *Queue);
void   ReleaseQueue(queue *Queue);
void   DestroyQueue(queue *Queue);
