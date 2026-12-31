/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "tlsf.h"

#include <shared.h>
#include <util/alloc.h>
#include <util/array.h>
#include <util/os/mem.h>
#include <util/scalar.h>

static array
TLSFAllocProc(
	unused void * nullable AllocData,
	unused alloc_op		   Op,
	unused array		   Data,
	unused usize		   Size,
	unused usize		   Align
)
{ return nullarr; }

allocator
CreateTLSFAllocator(usize InitialCapacity, usize DefaultAlign)
{
	if (!DefaultAlign) DefaultAlign = (2 << SIZE_ALIGN_EXP);
	else DefaultAlign = RaiseToPow2(DefaultAlign);

	usize PageSize	= GetPageSize();
	InitialCapacity = ALIGN_UP(InitialCapacity, PageSize);
	return (allocator){nullptr, TLSFAllocProc};
}
