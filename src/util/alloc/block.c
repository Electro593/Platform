/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "block.h"

#include <os.h>
#include <shared.h>
#include <util/alloc.h>
#include <util/array.h>
#include <util/scalar.h>

static array
BlockAllocator(
	unused void * nullable AllocData,
	unused alloc_op		   Op,
	unused array		   Data,
	unused usize		   Size,
	unused usize		   Align
)
{ return nullarr; }

allocator
CreateBlockAllocator(usize InitialCapacity, usize DefaultAlign)
{
	if (!DefaultAlign) DefaultAlign = (2 << SIZE_ALIGN_EXP);
	else DefaultAlign = AlignUpPow2(DefaultAlign);

	usize PageSize	= GetPageSize();
	InitialCapacity = ALIGN_UP(InitialCapacity, PageSize);
	return (allocator){nullptr, BlockAllocator};
}
