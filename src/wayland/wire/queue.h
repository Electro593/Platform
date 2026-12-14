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
#include "timeout.h"

#include <platform/shared.h>
#include <shared.h>
#include <wayland/wire.h>

struct client;

typedef struct queue {
	struct client		 *Client;
	struct queue * atomic Redirect;

	atomic usize Ref;

	mutex_handle EventLock;
	event		*Next;
	event		*Last;

	wl_queue Wl;
} queue;

queue *ToQueue(wl_queue *WlQueue);

queue *CreateQueue(struct client *Client);
void   AcquireQueue(queue *Queue);
void   ReleaseQueue(queue *Queue, bool Destroy);

bool NextEvent(queue *Queue, timeout Timeout);

void MergeQueues(queue *Src, queue *Dest);
