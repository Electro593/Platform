/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "protocol/wire.h"
#include "protocol/wli.h"

#include <shared.h>

#define MIN_CLIENT_OBJECT_ID 1
#define MIN_SERVER_OBJECT_ID 0xFF000000

// The first 25 chunks (32 - (8 - 1)) store client object refs, and
// increase in capacity: 2^8, 2^8, 2^9, 2^10, ..., 2^30, (2^31 - 2^24). The
// following 17 chunks store server object refs, and go as follows: 2^8,
// 2^8, 2^9, ..., 2^22, 2^23.
#define INITIAL_OBJECT_CAPACITY_EXP 8
#define CLIENT_CHUNK_COUNT			(32 - (INITIAL_OBJECT_CAPACITY_EXP - 1))
#define SERVER_CHUNK_COUNT			(24 - (INITIAL_OBJECT_CAPACITY_EXP - 1))

typedef struct connection connection;

WLI_DEFINE_HEADER(WL_OBJECT)

typedef usize object_ref;

typedef struct object_id_range {
	struct object_id_range *Next;
	u32						Start;
	u32						End;
} object_id_range;

typedef struct object {
	wl_object Wl;
} object;

typedef struct display_object {
	object			   Object;
	connection * const Connection;
} display_object;

object	   *WlObjectToObject(wl_object *WlObject);
connection *GetObjectConnection(object *Object);

void LinkEventQueue(object *Object, wl_event_queue *EventQueue);

u32	 AllocateObjectId(connection *Connection);
void FreeObjectId(connection *Connection, u32 Id);

object *CreateObject(
	connection		   *Connection,
	const wl_interface *Interface,
	u32					Id,
	u32					Version,
	wl_event_queue	   *EventQueue
);
object *CreateChildObject(
	object			   *Parent,
	const wl_interface *Interface,
	u32					Id,
	u32					Version
);
object *AcquireObject(connection *Connection, u32 Id);
void	ReleaseObject(object *Object);
void	DestroyObject(object *Object);
