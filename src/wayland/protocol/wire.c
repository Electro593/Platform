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
WlFixed(s32 Whole, u08 Fraction)
{
	Assert(-0x800000 <= Whole && Whole <= 0x7FFFFF);
	return (Whole * 256) | Fraction;
}

r32
WlFixedToR32(wl_fixed WlFixed)
{ return (r32) WlFixed / 256.0f; }

wl_fixed
WlFixedFromR32(r32 Value)
{ return (wl_fixed) (Value * 256.0f); }

r64
WlFixedToR64(wl_fixed WlFixed)
{ return (r64) WlFixed / 256.0; }

wl_fixed
WlFixedFromR64(r64 Value)
{ return (wl_fixed) (Value * 256.0); }

wl_array
WlArray(wl_uint Size, void *Data)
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
WlEventQueueCreate(const wl_display *Display)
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
