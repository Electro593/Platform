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

alloc_caps
AllocCaps(allocator Allocator)
{
	alloc_caps Caps;
	Allocator.Proc(Allocator.Data, ALLOC_CAPS, &Caps, 0, 0);
	return Caps;
}

void * nullable
AllocNew(allocator Allocator, usize Size, u08 Align)
{ return Allocator.Proc(Allocator.Data, ALLOC_NEW, nullptr, Size, Align); }

void * nullable
AllocResize(
	allocator Allocator,
	void * nullable restrict Data,
	usize Size,
	u08	  Align
)
{ return Allocator.Proc(Allocator.Data, ALLOC_RESIZE, Data, Size, Align); }

void
AllocFree(allocator Allocator, void * nullable restrict Data)
{ Allocator.Proc(Allocator.Data, ALLOC_FREE, Data, 0, 0); }

bool
AllocOwns(allocator Allocator, void * nullable restrict Data)
{ return Allocator.Proc(Allocator.Data, ALLOC_OWNS, Data, 0, 0); }
