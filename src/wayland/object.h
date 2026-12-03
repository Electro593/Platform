/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "connection.h"
#include "protocol/wire.h"
#include "protocol/wli.h"

#include <shared.h>

WLI_DEFINE_HEADER(WL_OBJECT)

typedef struct object_id_range {
	struct object_id_range *Next;
	u32						Start;
	u32						End;
} object_id_range;

typedef struct object {
	_Atomic b08 Destroyed;

	wl_object Wl;
} object;

typedef struct display_object {
	connection *Connection;
	object		Object;
} display_object;

typedef struct connection_objects {
} connection_objects;

object		   *WlObjectToObject(wl_object *WlObject);
display_object *WlDisplayToDisplayObject(wl_display *WlDisplay);

connection *GetObjectConnection(object *Object);

void LinkEventQueue(object *Object, wl_event_queue *WlEventQueue);

u32	 AllocateObjectId(connection *Connection);
void FreeObjectId(connection *Connection, u32 Id);

object *AcquireObject(connection *Connection, u32 Id);
void	ReleaseObject(object *Object);

object *CreateObject(
	connection		   *Connection,
	const wl_interface *Interface,
	u32					Id,
	u32					Version
);
object *CreateClientObject(object *Parent, const wl_interface *Interface);
void	DestroyObject(object *Object);
