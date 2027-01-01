/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <shared.h>
#include <util/alloc.h>
#include <util/array.h>
#include <util/basic.h>
#include <util/context.h>
#include <util/scalar.h>
#include <util/string.h>

alloc_caps
AllocCaps(allocator Allocator)
{
	alloc_caps Caps = {
		.SupportedOps = ALLOC_NEW,
		.Granularity  = 1,
		.DefaultAlign = 2 * alignof(void *),
		.MaxSize	  = USIZE_MAX,
		.Name		  = STR("unnamed allocator")
	};
	if (!Allocator.Proc) return Caps;
	array Arr = {sizeof(Caps), (u08 *) &Caps};
	Allocator.Proc(Allocator.Data, ALLOC_CAPS, Arr, 0, 0);

	return Caps;
}

array
AllocNew(allocator Allocator, usize Size, usize Align)
{
	if (!Allocator.Proc) return nullarr;
	if (!Size) return nullarr;
	if (Size > AllocCaps(Allocator).MaxSize) return nullarr;
	Align = RaiseToPow2(Align);
	return Allocator.Proc(Allocator.Data, ALLOC_NEW, nullarr, Size, Align);
}

array
AllocResize(allocator Allocator, array Data, usize Size, usize Align)
{
	if (!Allocator.Proc) return nullarr;

	if (!Size) {
		AllocFree(Allocator, Data);
		return nullarr;
	}

	Align	  = RaiseToPow2(Align);
	array New = Allocator.Proc(Allocator.Data, ALLOC_RESIZE, Data, Size, Align);
	if (New.Data) return New;

	New = AllocNew(Allocator, Size, Align);
	if (New.Data) {
		if (Data.Data) ArrayCopy(New, Data);
		AllocFree(Allocator, Data);
	}
	return New;
}

void
AllocFree(allocator Allocator, array Data)
{
	if (!Allocator.Proc) return;
	Allocator.Proc(Allocator.Data, ALLOC_FREE, Data, 0, 0);
}

alloc_frame * nullable
AllocPush(allocator Allocator)
{
	if (!Allocator.Proc) return nullptr;
	return Allocator.Proc(Allocator.Data, ALLOC_PUSH, nullarr, 0, 0).Data;
}

void
AllocPop(allocator Allocator, alloc_frame * nullable Frame)
{
	if (!Allocator.Proc) return;
	if (!Frame) return;
	array Arr = EArray(Frame);
	Allocator.Proc(Allocator.Data, ALLOC_POP, Arr, 0, 0);
}

void
AllocReset(allocator Allocator)
{
	if (!Allocator.Proc) return;
	Allocator.Proc(Allocator.Data, ALLOC_RESET, nullarr, 0, 0);
}

void
AllocDestroy(allocator Allocator)
{
	if (!Allocator.Proc) return;
	Allocator.Proc(Allocator.Data, ALLOC_DESTROY, nullarr, 0, 0);
}

bool
AllocOwns(allocator Allocator, array Data)
{
	if (!Allocator.Proc) return false;
	return Allocator.Proc(Allocator.Data, ALLOC_OWNS, Data, 0, 0).Data;
}

alloc_stats
AllocStats(allocator Allocator)
{
	alloc_stats Stats = {};
	if (!Allocator.Proc) return Stats;
	array Arr = {sizeof(Stats), (u08 *) &Stats};
	Allocator.Proc(Allocator.Data, ALLOC_STATS, Arr, 0, 0);
	return Stats;
}

void
AllocTrim(allocator Allocator)
{
	if (!Allocator.Proc) return;
	Allocator.Proc(Allocator.Data, ALLOC_TRIM, nullarr, 0, 0);
}

array
Alloc(usize Size)
{ return AllocAligned(Size, 0); }

array
AllocAligned(usize Size, usize Align)
{ return AllocNew(GetContext()->Allocator, Size, Align); }

bool
Realloc(array * nonnull Data, usize Size)
{ return ReallocAligned(Data, Size, 0); }

bool
ReallocAligned(array * nonnull Data, usize Size, usize Align)
{
	array Resized = AllocResize(GetContext()->Allocator, *Data, Size, Align);
	if (!Resized.Data) return false;
	*Data = Resized;
	return true;
}

void
Free(array * nonnull Data)
{
	AllocFree(GetContext()->Allocator, *Data);
	*Data = nullarr;
}

array
AllocTemp(usize Size)
{ return AllocTempAligned(Size, 0); }

array
AllocTempAligned(usize Size, usize Align)
{ return AllocNew(GetContext()->TempAllocator, Size, Align); }

alloc_frame * nullable
PushTemp()
{ return AllocPush(GetContext()->TempAllocator); }

void
PopTemp(alloc_frame * nullable * nonnull Frame)
{
	AllocPop(GetContext()->TempAllocator, *Frame);
	*Frame = nullptr;
}

void
ResetTemp()
{ AllocReset(GetContext()->TempAllocator); }

array
AllocateFromBacking(
	allocator				   Backing,
	usize					   Size,
	usize					   Align,
	usize					   MetaSize,
	usize					   MetaAlign,
	void * nullable * nullable MetaOut
)
{
	Assert(Size);

	if (!MetaSize) {
		Assert(!MetaAlign);
		Assert(!MetaOut);
		return AllocNew(Backing, Size, Align);
	}

	Assert(MetaAlign);
	Assert(MetaOut);
	*MetaOut = nullptr;

	usize ReqSize	  = ALIGN_UP(Size, MetaAlign) + MetaSize;
	usize Granularity = AllocCaps(Backing).Granularity;
	usize DataSize	  = (ReqSize + Granularity - 1) / Granularity * Granularity;
	DataSize		  = MIN(DataSize, AllocCaps(Backing).MaxSize);
	DataSize		  = ALIGN_DOWN(DataSize - MetaSize, MetaAlign) + MetaSize;
	if (DataSize < ReqSize) return nullarr;

	array Data = AllocNew(Backing, DataSize, MAX(Align, MetaAlign));
	if (!Data.Data) return nullarr;

	auto  Base	   = AssertNonnull(Data.Data);
	usize MetaBase = (usize) Base + Data.Size - MetaSize;
	Assert(MetaBase == ALIGN_DOWN(MetaBase, MetaAlign));
	Assert(MetaBase >= (usize) Base + Size);
	Data.Size = (usize) MetaBase - (usize) Base;
	*MetaOut  = (void *) MetaBase;
	return Data;
}
