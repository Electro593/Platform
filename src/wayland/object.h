/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "util/set.h"
#include "wayland/protocol/wire.h"

typedef struct object_id_range {
	struct object_id_range *Next;
	u32						Start;
	u32						End;
} object_id_range;

typedef struct connection_objects {
	mutex_handle	 Lock;
	object_id_range *FreeIds;
	hashmap			 IdMap;
} connection_objects;

typedef struct object {
	u32 Id;
	u32 Version;

	wl_interface	  *Interface;
	struct connection *Connection;

	mutex_handle	Lock;
	wl_event_queue *EventQueue;

	vptr UserData;

	void (*Methods[])(wl_object *This, ...);
} object;

wl_object *ObjectToWlObject(object *Object);
object	  *WlObjectToObject(wl_object *WlObject);

u32				   ObjectId(object *Object);
u32				   ObjectVersion(object *Object);
string			   ObjectName(object *Object);
wl_interface	  *ObjectInterface(object *Object);
struct connection *ObjectConnection(object *Object);

wl_interface_method *RequestMethod(object *Object, u16 Opcode);
wl_interface_method *EventMethod(object *Object, u16 Opcode);

wl_event_queue *GetEventQueue(object *Object);
void			SetEventQueue(object *Object, wl_event_queue *EventQueue);

vptr GetUserData(object *Object);
void SetUserData(object *Object, vptr UserData);

u32	 AllocateObjectId(struct connection *Connection);
void FreeObjectId(struct connection *Connection, u32 Id);

object *GetObject(object *Parent, u32 Id);
object *CreateObject(
	struct connection *Connection,
	wl_interface	  *Interface,
	u32				   Id,
	u32				   Version
);
object *CreateClientObject(object *Parent, wl_interface *Interface);
void	DestroyObject(object *Object);
