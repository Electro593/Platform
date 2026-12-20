/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <shared.h>
#include <util/alloc.h>
#include <util/context.h>

alloc_caps
AllocCaps(allocator Allocator)
{
	alloc_caps Caps;
	array	   Arr = {sizeof(Caps), (u08 *) &Caps};
	Allocator.Proc(Allocator.Data, ALLOC_CAPS, Arr, 0, 0);
	return Caps;
}

array
AllocNew(allocator Allocator, usize Size, usize Align)
{ return Allocator.Proc(Allocator.Data, ALLOC_NEW, nullarr, Size, Align); }

array
AllocResize(allocator Allocator, array Data, usize Size, usize Align)
{ return Allocator.Proc(Allocator.Data, ALLOC_RESIZE, Data, Size, Align); }

void
AllocFree(allocator Allocator, array Data)
{ Allocator.Proc(Allocator.Data, ALLOC_FREE, Data, 0, 0); }

bool
AllocOwns(allocator Allocator, array_view Data)
{
	array Arr = {Data.Size, (u08 *) Data.Data};
	return Allocator.Proc(Allocator.Data, ALLOC_OWNS, Arr, 0, 0).Data;
}

alloc_frame
AllocPush(allocator Allocator)
{ return Allocator.Proc(Allocator.Data, ALLOC_FRAME, nullarr, 0, 0).Data; }

void
AllocPop(allocator Allocator, alloc_frame Frame)
{
	if (!Frame) return;
	array Arr = {0, (void *) Frame};
	Allocator.Proc(Allocator.Data, ALLOC_FRAME, Arr, 0, 0);
}

void
AllocReset(allocator Allocator)
{ Allocator.Proc(Allocator.Data, ALLOC_RESET, nullarr, 0, 0); }

void
AllocDestroy(allocator Allocator)
{ Allocator.Proc(Allocator.Data, ALLOC_DESTROY, nullarr, 0, 0); }

array
Alloc(usize Size)
{ return AllocNew(GetContext()->Allocator, Size, 0); }

array
AllocAligned(usize Size, usize Align)
{ return AllocNew(GetContext()->Allocator, Size, Align); }

void
Realloc(array * nonnull Data, usize Size)
{
	array Resized = AllocResize(GetContext()->Allocator, *Data, Size, 0);
	MemCpy(Data, &Resized, sizeof(array));
}

void
ReallocAligned(array * nonnull Data, usize Size, usize Align)
{
	array Resized = AllocResize(GetContext()->Allocator, *Data, Size, Align);
	MemCpy(Data, &Resized, sizeof(array));
}

void
Free(array * nonnull Data)
{ AllocFree(GetContext()->Allocator, *Data); }

array
AllocTemp(usize Size)
{ return AllocNew(GetContext()->TempAllocator, Size, 0); }

array
AllocTempAligned(usize Size, usize Align)
{ return AllocNew(GetContext()->TempAllocator, Size, Align); }

alloc_frame
PushTemp()
{ return AllocPush(GetContext()->TempAllocator); }

void
PopTemp(alloc_frame Frame)
{ AllocPop(GetContext()->TempAllocator, Frame); }

void
ResetTemp()
{ AllocReset(GetContext()->TempAllocator); }
