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

#define OBJECT_REFCOUNT_BITS (_WORD_SIZE == 64 ? 15 : 7)

WLI_DEFINE_HEADER(WL_OBJECT)

typedef struct object_id_range {
	struct object_id_range *Next;
	u32						Start;
	u32						End;
} object_id_range;

typedef struct object {
	wl_object Wl;
} object;

typedef struct display_object {
	object		Object;
	connection *Connection;
} display_object;

object *WlObjectToObject(wl_object *WlObject);

connection *GetObjectConnection(object *Object);

void LinkEventQueue(object *Object, wl_event_queue *EventQueue);

u32	 AllocateObjectId(connection *Connection);
void FreeObjectId(connection *Connection, u32 Id);

object *AcquireObject(connection *Connection, u32 Id);
void	ReleaseObject(object *Object, b08 Destroy);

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
