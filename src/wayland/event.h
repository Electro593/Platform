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
} event;

typedef struct queue {
	wl_queue Wl;

	client * const Client;

	atomic u32 RefCount;
} queue;

queue *ToQueue(wl_queue *WlQueue);

queue *CreateQueue(client *Client);

/// \warning Must not be called after \p Queue is destroyed.
void AcquireQueue(queue *Queue);

/// \warning Must not be called after \p Queue is destroyed.
void ReleaseQueue(queue *Queue);

/// \warning Must not be called after \p Queue is destroyed.
void DestroyQueue(queue *Queue);
