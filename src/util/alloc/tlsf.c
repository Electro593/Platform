/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "tlsf.h"

#include "../alloc.h"

#include <shared.h>
#include <util/alloc.h>
#include <util/array.h>
#include <util/basic.h>
#include <util/scalar.h>

unused static void
TlsfMapping(usize Size, usize * nonnull FlOut, usize * nonnull SlOut)
{
	*FlOut = Log2(Size);
	*SlOut = (Size ^ (1 << *FlOut)) >> (*FlOut - TLSF_SLI);
}

static array
TlsfAllocProc(
	unused void * nullable AllocData,
	unused alloc_op		   Op,
	unused array		   Data,
	unused usize		   Size,
	unused usize		   Align
)
{ return nullarr; }

allocator
CreateTlsfAllocator(
	allocator Backing,
	usize	  InitialCapacity,
	usize	  DefaultAlign
)
{
	if (!DefaultAlign) DefaultAlign = 2 * alignof(void *);
	else DefaultAlign = RaiseToPow2(DefaultAlign);
	if (!InitialCapacity) InitialCapacity = 64 * 1024;

	tlsf_alloc * nullable TlsfAlloc;

	array Data = AllocateFromBacking(
		Backing,
		InitialCapacity,
		0,
		sizeof(tlsf_alloc),
		alignof(tlsf_alloc),
		(void *) &TlsfAlloc
	);
	if (!TlsfAlloc) return (allocator){};

	tlsf_free_block * nonnull First = AssertNonnull(Data.Data);
	InitT(*First, .Header = {.Meta = Data.Size | TLSF_META_FREE});

	InitT(
		*TlsfAlloc,
		.Pool		  = {{TLSF_META_LAST, (void *) First}, nullptr, Data},
		.Backing	  = Backing,
		.DefaultAlign = DefaultAlign
	);

	return (allocator){TlsfAlloc, TlsfAllocProc};
}
