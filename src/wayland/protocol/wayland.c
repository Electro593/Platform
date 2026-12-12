/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "protocol.h"

#include <shared.h>
#include <util/memory.h>
#include <wayland.h>

wl_fixed
WlFixed(s32 Whole, u08 Fraction)
{ return (wl_fixed){Whole, Fraction}; }

r32
WlFixedToR32(wl_fixed Fixed)
{ return (r32) ((Fixed.Whole * 256) | Fixed.Fraction) / 256.0f; }

wl_fixed
WlFixedFromR32(r32 Value)
{ return WlFixed(Value, (Value < 0 ? -Value : Value) * 256.0f); }

r64
WlFixedToR64(wl_fixed Fixed)
{ return (r64) ((Fixed.Whole * 256) | Fixed.Fraction) / 256.0; }

wl_fixed
WlFixedFromR64(r64 Value)
{ return WlFixed(Value, (Value < 0 ? -Value : Value) * 256.0); }

wl_array
WlArray(wl_uint Size, void *Data)
{ return (wl_array){Size, Data}; }

wl_array
WlArrayClone(heap *Heap, wl_array Array)
{
	if (!Array.Size) return WlArray(0, nullptr);
	u32 *Data =
		Heap ? Heap_AllocateA(Heap, Array.Size) : Stack_Allocate(Array.Size);
	if (Data) Mem_Cpy(Data, Array.Data, Array.Size);
	return WlArray(Array.Size, Data);
}

void
WlArrayFree(wl_array Array)
{ Heap_FreeA(Array.Data); }
