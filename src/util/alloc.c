/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <os.h>
#include <shared.h>
#include <util/alloc.h>
#include <util/array.h>
#include <util/basic.h>
#include <util/context.h>
#include <util/scalar.h>

alloc_caps
AllocCaps(allocator Allocator)
{
	alloc_caps Caps = {};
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
	return Allocator.Proc(Allocator.Data, ALLOC_NEW, nullarr, Size, Align);
}

array
AllocResize(allocator Allocator, array Data, usize Size, usize Align)
{
	if (!Allocator.Proc) return nullarr;
	Assert(AllocOwns(Allocator, Data));

	if (!Size) {
		AllocFree(Allocator, Data);
		return nullarr;
	}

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
	Assert(AllocOwns(Allocator, Data));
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

array
Alloc(usize Size)
{ return AllocNew(GetContext()->Allocator, Size, 0); }

array
AllocAligned(usize Size, usize Align)
{ return AllocNew(GetContext()->Allocator, Size, Align); }

bool
Realloc(array * nonnull Data, usize Size)
{
	*Data = AllocResize(GetContext()->Allocator, *Data, Size, 0);
	return Data->Data;
}

bool
ReallocAligned(array * nonnull Data, usize Size, usize Align)
{
	*Data = AllocResize(GetContext()->Allocator, *Data, Size, Align);
	return Data->Data;
}

void
Free(array * nonnull Data)
{
	AllocFree(GetContext()->Allocator, *Data);
	*Data = nullarr;
}

array
AllocTemp(usize Size)
{ return AllocNew(GetContext()->TempAllocator, Size, 0); }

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

usize
AlignOsAllocSize(usize Size, usize Align)
{
	Assert(AlignUpPow2(Align) == Align);
	usize PageSize = GetPageSize();
	if (Align < PageSize) Align = PageSize;
	return ALIGN_UP(Size, Align) + Align - PageSize;
}
