/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <platform/platform.h>
#include "wayland/protocol/wire.h"
#include "wayland/object.h"

wl_fixed
WlFixed(u32 Whole, u08 Fraction)
{
	Assert(!(Whole >> 24));
	return (Whole << 8) | Fraction;
}

r32
WlFixedToR32(wl_fixed WlFixed)
{ return (r32) WlFixed / 256.0f; }

wl_fixed
WlFixedFromR32(r32 Value)
{ return (wl_fixed) (Value * 256.0f); }

wl_string
WlString(c08 *Text)
{
	if (!Text) return EString();
	return CLEString(
		Text,
		Mem_BytesUntil((u08 *) Text, 0),
		STRING_ENCODING_UTF8
	);
}

b08
WlStringIsNull(wl_string WlString)
{ return !WlString.Text; }

b08
WlStringIsEmpty(wl_string WlString)
{ return WlString.Text && !WlString.Length; }

string
WlStringToString(wl_string WlString)
{ return WlString; }

wl_string
WlStringFromString(string String)
{
	Assert(String_FindCharFromLeft(String, 0) == -1);
	return String;
}

wl_array
WlArray(u32 Size, vptr Data)
{ return (wl_array){ .Size = Size, .Data = Data }; }

b08
WlArrayIsEmpty(wl_array WlArray)
{ return !WlArray.Size; }

wl_event_queue *
WlObjectEventQueue(wl_object *WlObject)
{ return GetEventQueue(WlObjectToObject(WlObject)); }

void
WlObjectSetEventQueue(wl_object *WlObject, wl_event_queue *WlEventQueue)
{ SetEventQueue(WlObjectToObject(WlObject), WlEventQueue); }

vptr
WlObjectUserData(wl_object *WlObject)
{ return GetUserData(WlObjectToObject(WlObject)); }

void
WlObjectSetUserData(wl_object *WlObject, vptr UserData)
{ SetUserData(WlObjectToObject(WlObject), UserData); }
