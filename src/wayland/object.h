/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "macro.h"

#include <shared.h>
#include <wayland.h>
#include <wayland/core.h>

#define MIN_CLIENT_OBJECT_ID 1
#define MIN_SERVER_OBJECT_ID 0xFF000000

// The first 25 chunks (32 - (8 - 1)) store client object refs, and
// increase in capacity: 2^8, 2^8, 2^9, 2^10, ..., 2^30, (2^31 - 2^24). The
// following 17 chunks store server object refs, and go as follows: 2^8,
// 2^8, 2^9, ..., 2^22, 2^23.
#define INITIAL_OBJECT_CAPACITY_EXP 8
#define CLIENT_CHUNK_COUNT			(32 - (INITIAL_OBJECT_CAPACITY_EXP - 1))
#define SERVER_CHUNK_COUNT			(24 - (INITIAL_OBJECT_CAPACITY_EXP - 1))

struct client;
struct queue;

typedef usize object_ref;

typedef struct object_id_range {
	struct object_id_range *Next;
	u32						Start;
	u32						End;
} object_id_range;

WL_DEFINE_HEADER(WL_OBJECT)

typedef struct object {
	bool IsShim;

	wl_object Wl;
} object;

typedef struct display_object {
	struct client * const Client;

	object Object;
} display_object;

WL_DEFINE_SECTION()

const object  *ToObject(const wl_object *WlObject);
object		  *ToObjectMut(wl_object *WlObject);
struct client *ObjectClient(const object *Object);

wl_display *ClientDisplay(struct client *Client);

void LinkQueue(object *Object, struct queue *Queue);

u32	 AllocateObjectId(struct client *Client);
void FreeObjectId(struct client *Client, u32 Id);

void InitObjects(struct client *Client);

object *CreateObject(
	struct client	   *Client,
	u32					Id,
	u32					Version,
	const wl_interface *Interface,
	wl_queue		   *WlQueue
);
object *CreateChildObject(
	const object	   *Parent,
	const wl_interface *Interface,
	u32					Version,
	u32					Id
);
object *CreateShimObject(const object *Object);

/// \pre The calling thread must have already acquired the object.
object *GetObject(const struct client *Client, u32 Id);

object *
AcquireObject(struct client *Client, u32 Id, const wl_interface **InterfaceOut);
void ReleaseObject(struct client *Client, u32 Id, bool Destroy);
void DestroyObject(object *Object, bool FollowShim);
