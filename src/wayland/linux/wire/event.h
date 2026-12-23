/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <shared.h>
#include <wayland/wire.h>

struct client;

typedef struct event {
	struct event *Next;

	const wl_interface *Interface;

	u32 ObjectId;
	u16 Opcode;
	u16 WordCount;

	usize FileCount;

	wl_uint Data[];
} event;

void DestroyEvent(
	struct client *Client,
	event		  *Event,
	bool		   Dispatched,
	bool		   Handled
);

event *ReadEvent(struct client *Client);

void HandleEvent(struct client *Client, event *Event);
