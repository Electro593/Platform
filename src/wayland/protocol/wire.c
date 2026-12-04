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
#include "private.h"

#include <shared.h>
#include <util/memory.h>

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

wl_array
WlArray(u32 Size, void *Data)
{ return (wl_array){ .Size = Size, .Data = Data }; }

wl_array
WlArrayClone(heap *Heap, wl_array Array)
{
	if (!Array.Size) return WlArray(0, nullptr);
	u32 *Data =
		Heap ? Heap_AllocateA(Heap, Array.Size) : Stack_Allocate(Array.Size);
	Mem_Cpy(Data, Array.Data, Array.Size);
	return WlArray(Array.Size, Data);
}

void
WlArrayFree(wl_array Array)
{ Heap_FreeA(Array.Data); }

wl_event_queue *
WlEventQueueCreate(wl_display *Display)
{
	if (!Display) return nullptr;
	display_object *DisplayObject =
		(display_object *) WlObjectToObject((wl_object *) Display);
	return CreateEventQueue(DisplayObject->Connection);
}

void
WlEventQueueDestroy(wl_event_queue *WlEventQueue)
{
	if (!WlEventQueue) return;
	DestroyEventQueue(WlEventQueue);
}
