/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "platform/platform.h"
#include "wayland/event.h"
#include "wayland/io.h"

wl_object *
ObjectToWlObject(object *Object)
{
	Assert(Object);
	return (wl_object *) (Object + 1);
}

object *
WlObjectToObject(wl_object *WlObject)
{
	Assert(WlObject);
	return (object *) WlObject - 1;
}

u32
ObjectId(object *Object)
{
	Assert(Object);
	Assert(Object->Id);
	return Object->Id;
}

u32
ObjectVersion(object *Object)
{
	Assert(Object);
	Assert(Object->Version >= 1);
	Assert(Object->Version <= ObjectInterface(Object)->MaxVersion);
	return Object->Version;
}

string
ObjectName(object *Object)
{
	wl_interface *Interface = ObjectInterface(Object);
	Assert(Interface->Name);
	return CString(Interface->Name);
}

wl_interface *
ObjectInterface(object *Object)
{
	Assert(Object);
	Assert(Object->Interface);
	return Object->Interface;
}

connection *
ObjectConnection(object *Object)
{
	Assert(Object);
	Assert(Object->Connection);
	Assert(IsConnected(Object->Connection));
	return Object->Connection;
}

struct wl_interface_method *
RequestMethod(object *Object, u16 Opcode)
{
	wl_interface *Interface = ObjectInterface(Object);
	Assert(Opcode < Interface->RequestCount);
	return &Interface->Methods[Opcode];
}

struct wl_interface_method *
EventMethod(object *Object, u16 Opcode)
{
	wl_interface *Interface = ObjectInterface(Object);
	Assert(Opcode < Interface->EventCount);
	return &Interface->Methods[Interface->RequestCount + Opcode];
}

wl_event_queue *
GetEventQueue(object *Object)
{
	Assert(Object);
	return Object->EventQueue;
}

void
SetEventQueue(object *Object, wl_event_queue *WlEventQueue)
{
	Assert(Object);
	Platform_LockMutex(&Object->Lock);
	if (Object->EventQueue) UnlinkEventQueue(&Object->EventQueue);
	if (WlEventQueue) LinkEventQueue(&Object->EventQueue, WlEventQueue);
	Platform_UnlockMutex(&Object->Lock);
}

vptr
GetUserData(object *Object)
{
	Assert(Object);
	return Object->UserData;
}

void
SetUserData(object *Object, vptr UserData)
{
	Assert(Object);
	Object->UserData = UserData;
}

u32
AllocateObjectId(connection *Connection)
{
	connection_objects *Objects = ConnectionObjects(Connection);
	Platform_LockMutex(&Objects->Lock);

	object_id_range *Range = Objects->FreeIds;
	if (!Range)
		ConnectionError(
			Connection,
			"Cannot allocate object id: all client ids are in use."
		);

	u32 Id = Range->Start;
	Range->Start++;
	if (Range->Start == Range->End) {
		Objects->FreeIds = Range->Next;
		Heap_FreeA(Range);
	}

	Platform_UnlockMutex(&Objects->Lock);
	return Id;
}

void
FreeObjectId(connection *Connection, u32 Id)
{
	connection_objects *Objects = ConnectionObjects(Connection);
	Platform_LockMutex(&Objects->Lock);

	Assert(Id > 0);
	Assert(Id < 0xFF000000);

	object_id_range **Range = &Objects->FreeIds;
	while (*Range && (*Range)->End + 1 < Id) Range = &(*Range)->Next;

	if (!*Range || Id < (*Range)->Start - 1) {
		object_id_range *NewRange =
			Heap_AllocateA(ConnectionHeap(Connection), sizeof(*NewRange));

		*NewRange = (object_id_range){ .Start = Id, .End = Id, .Next = *Range };
		*Range	  = NewRange;
	} else if ((*Range)->End + 1 == Id) {
		object_id_range *Next = (*Range)->Next;
		if (Next && Next->Start == Id + 1) {
			(*Range)->End  = Next->End;
			(*Range)->Next = Next->Next;
			Heap_FreeA(Next);
		} else {
			(*Range)->End++;
		}
	} else {
		(*Range)->Start--;
	}

	Platform_UnlockMutex(&Objects->Lock);
}

object *
GetObject(object *Parent, u32 Id)
{
	object	   *Object;
	connection *Connection = ObjectConnection(Parent);

	connection_objects *Objects = ConnectionObjects(Connection);
	Platform_LockMutex(&Objects->Lock);
	HashMap_Get(&Objects->IdMap, &Id, &Object);
	Platform_UnlockMutex(&Objects->Lock);

	return Object;
}

static usize
ObjectSize(wl_interface *Interface)
{
	Assert(Interface);
	usize MethodCount = Interface->RequestCount + Interface->EventCount;
	return sizeof(object) + sizeof(Interface->Methods[0]) * MethodCount;
}

object *
CreateObject(
	connection	 *Connection,
	wl_interface *Interface,
	u32			  Id,
	u32			  Version
)
{
	object *Object =
		Heap_AllocateA(ConnectionHeap(Connection), ObjectSize(Interface));

	*Object = (object){
		.Id			= Id,
		.Version	= Version,
		.Interface	= Interface,
		.Connection = Connection,
	};

	Platform_CreateMutex(&Object->Lock);

	for (usize I = 0; I < Interface->RequestCount; I++)
		Object->Methods[I] = Interface->Methods[I].Function;

	if (Object->Version > Interface->MaxVersion) {
		ObjectWarning(
			Object,
			"Object will be downgraded to maximum version %d.",
			Interface->MaxVersion
		);
		Object->Version = Interface->MaxVersion;
	}

	if (Interface->Deprecated) ObjectWarning(Object, "Object is deprecated.");

	connection_objects *Objects = ConnectionObjects(Connection);
	Platform_LockMutex(&Objects->Lock);
	HashMap_Add(&Objects->IdMap, &Id, &Object);
	Platform_UnlockMutex(&Objects->Lock);

	return Object;
}

object *
CreateClientObject(object *Parent, wl_interface *Interface)
{
	connection *Connection = ObjectConnection(Parent);
	return CreateObject(
		Connection,
		Interface,
		AllocateObjectId(Connection),
		ObjectVersion(Parent)
	);
}

void
DestroyObject(object *Object)
{
	connection		   *Connection = ObjectConnection(Object);
	connection_objects *Objects	   = ConnectionObjects(Connection);

	u32 Id = ObjectId(Object);

	Platform_LockMutex(&Objects->Lock);
	b08 Removed = HashMap_Remove(&Objects->IdMap, &Id, NULL, NULL);
	Platform_UnlockMutex(&Objects->Lock);
	Assert(Removed);

	SetEventQueue(Object, NULL);

	Platform_DestroyMutex(&Object->Lock);
	Heap_FreeA(Object);
}
