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

#include <platform/shared.h>
#include <shared.h>

WLI_DEFINE_HEADER(WL_OBJECT)

typedef struct object_id_range {
	struct object_id_range *Next;
	u32						Start;
	u32						End;
} object_id_range;

typedef struct object {
	wl_object Header;

	u32 RefCount;
	b08 Destroyed;

	mutex_handle Lock;
	connection	*Connection;
} object;

typedef struct connection_objects {
} connection_objects;

const object *WlObjectToObject(const wl_object *WlObject);
object		 *WlObjectToObjectMut(wl_object *WlObject);
wl_object	 *ObjectToWlObjectMut(object *Object);

void LinkEventQueue(object *Object, wl_event_queue *WlEventQueue);

u32	 AllocateObjectId(connection *Connection);
void FreeObjectId(connection *Connection, u32 Id);

object *GetObject(const object *Parent, u32 Id);
object *CreateObject(
	connection		   *Connection,
	const wl_interface *Interface,
	u32					Id,
	u32					Version
);
object *CreateClientObject(const object *Parent, const wl_interface *Interface);
void	DestroyObject(object *Object);
