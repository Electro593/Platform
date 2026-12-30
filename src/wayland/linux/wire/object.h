/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "macro.h"

#include <shared.h>
#include <wayland/protocol/core.h>
#include <wayland/protocol/macro.h>
#include <wayland/wire.h>

#define MIN_CLIENT_OBJECT_ID 1
#define MIN_SERVER_OBJECT_ID 0xFF000000

#define CHUNK_SIZE_MIN_EXP	12
#define CHUNK_COUNT_MIN_EXP (CHUNK_SIZE_MIN_EXP - SIZE_ALIGN_EXP)
#define CLIENT_CHUNK_COUNT	(32 - (CHUNK_COUNT_MIN_EXP - 1))
#define SERVER_CHUNK_COUNT	(24 - (CHUNK_COUNT_MIN_EXP - 1))

struct client;
struct queue;

typedef usize object_ref;

typedef struct object_id_range {
	struct object_id_range *Next;
	u32						Start;
	u32						End;
} object_id_range;

typedef struct object {
	bool IsShim;

	wl_object Wl;
} object;

typedef struct display_object {
	struct client * const Client;

	object Object;
} display_object;

WL_DEFINE_SECTION()

const object *ToObject(const wl_object *WlObject);
object *ToObjectMut(wl_object *WlObject);
struct client *ObjectClient(const object *Object);

wl_display *ClientDisplay(struct client *Client);

struct queue *AcquireObjectQueue(const object *Object);
void LinkObjectQueue(object *Object, struct queue *Queue);

u32 AllocateObjectId(struct client *Client);
void FreeObjectId(struct client *Client, u32 Id);

display_object *CreateDisplayObject(struct client *Client);
void FreeDisplayObject(struct client *Client);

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
