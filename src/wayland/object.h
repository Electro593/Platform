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

typedef usize object_ref;

typedef struct object_id_range {
	struct object_id_range *Next;
	u32						Start;
	u32						End;
} object_id_range;

/// \warning This must be kept in sync with #_WLI_DEFINE_STRUCT.
typedef struct wl_object {
	const u32				   Id;
	const u32				   Version;
	const wl_interface * const Interface;
	wl_display * const		   Display;
	wl_event_queue * atomic	   EventQueue;
	const void * const atomic  UserData;
	void (* const CreateShim)(void);
	void (* const LinkEventQueue)(void);
	void (* const DestroyClient)(void);
	void (* const * const Requests)(void);
	void (* const atomic * const Events)(void);
} wl_object;

typedef struct object {
	wl_object Wl;

	struct object * const Base;
} object;

typedef struct display_object {
	object Object;

	connection * const Connection;
} display_object;

const object *WlObjectToObject(const wl_object *WlObject);
object		 *WlObjectToObjectMut(wl_object *WlObject);
connection	 *GetObjectConnection(const object *Object);

void LinkEventQueue(object *Object, wl_event_queue *EventQueue);

void InitObjectIds(connection *Connection);
u32	 AllocateObjectId(connection *Connection);
void FreeObjectId(connection *Connection, u32 Id);

object *CreateObject(
	connection		   *Connection,
	u32					Id,
	u32					Version,
	const wl_interface *Interface,
	wl_event_queue	   *EventQueue
);
object *CreateChildObject(
	const object	   *Parent,
	const wl_interface *Interface,
	u32					Version,
	u32					Id
);
object *CreateShimObject(object *Object);
object *AcquireObject(const connection *Connection, u32 Id);
void	ReleaseObject(object *Object);
void	DestroyObject(object *Object);

void HandleRequest(const object *WlObject, u16 Opcode, ...);
void HandleDestroy(object *WlObject, u16 Opcode, ...);
