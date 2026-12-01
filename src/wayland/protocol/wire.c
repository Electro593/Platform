/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "wire.h"

#include "../event.h"
#include "../method.h"
#include "../object.h"

#include <shared.h>
#include <util/memory.h>
#include <util/string.h>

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
WlString(c08 * restrict Text)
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

wl_array
WlArrayCopy(heap *Heap, wl_array Array)
{
	u32 *Data =
		Heap ? Heap_AllocateA(Heap, Array.Size) : Stack_Allocate(Array.Size);
	Mem_Cpy(Data, Array.Data, Array.Size);
	return WlArray(Array.Size, Data);
}

void
WlArrayFree(wl_array Array)
{ Heap_FreeA(Array.Data); }

void
WlObjectDestroy(wl_object *WlObject)
{ DestroyObject(WlObjectToObjectMut(WlObject)); }

void
WlObjectLinkEventQueue(wl_object *WlObject, wl_event_queue *EventQueue)
{ LinkEventQueue(WlObjectToObjectMut(WlObject), EventQueue); }

wl_event_queue *
WlDisplayCreateEventQueue(wl_display *Display)
{
	return CreateEventQueue(
		WlObjectToObjectMut((wl_object *) Display)->Connection
	);
}

void
WlEventQueueDestroy(wl_event_queue *WlEventQueue)
{ return DestroyEventQueue(WlEventQueue); }
