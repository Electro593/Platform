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
#include <util/scalar.h>
#include <wayland/wire.h>

wl_fixed
WlFixed(s32 Whole, u08 Fraction)
{ return (wl_fixed){Whole, Fraction}; }

r64
WlFixedToR64(wl_fixed Fixed)
{ return (r64) Fixed.Whole + (r64) Fixed.Fraction / 256.0; }

wl_fixed
WlFixedFromR64(r64 Value)
{
	r64_bits Bits = {.R64 = Value};
	if ((Bits.U64 & R64_EXPONENT_MASK) == R64_EXPONENT_MASK
		&& (Bits.U64 & R64_MANTISSA_MASK))
		return WlFixed(S32_MAX, U08_MAX);
	if (Value < -0x800000 - 1.0) return WlFixed(S32_MIN, 0);
	if (Value > 0x7FFFFF + 1.0) return WlFixed(S32_MAX, 0);
	r64 Scaled	 = Value * 256.0;
	s64 Rounded	 = (s64) (Scaled + (Scaled >= 0.0 ? 0.5 : -0.5));
	u08 Fraction = Rounded & 0xFF;
	return WlFixed((Rounded - Fraction) / 256, Fraction);
}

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
{
	// TODO: Accept const
	Heap_FreeA((void *) Array.Data);
}

wl_object *
WlObjectBase(const wl_object *WlObject)
{
	if (!WlObject) return nullptr;
	const object *Object = ToObject(WlObject);
	object		 *Base	 = GetObject(ObjectClient(Object), WlObject->Id);
	return Base ? &Base->Wl : nullptr;
}
