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
#include <util/string.h>

static void
TlsfMapping(usize Size, usize * nonnull FlOut, usize * nonnull SlOut)
{
	*FlOut = Log2(Size);
	*SlOut = (Size ^ (1 << *FlOut)) >> (*FlOut - TLSF_SLI);
}

static array
TlsfAllocNew(tlsf_alloc * nonnull TlsfAlloc, usize Size, usize Align)
{ return nullarr; }

static void
TlsfAllocFree(tlsf_alloc * nonnull TlsfAlloc, array Data)
{ }

static array
TlsfAllocResize(
	tlsf_alloc * nonnull TlsfAlloc,
	array				 Data,
	usize				 Size,
	usize				 Align
)
{ return nullarr; }

static void
TlsfAllocTrim(tlsf_alloc * nonnull TlsfAlloc)
{ }

static void
TlsfAllocReset(tlsf_alloc * nonnull TlsfAlloc)
{ }

static void
TlsfAllocDestroy(tlsf_alloc * nonnull TlsfAlloc)
{ }

static array
TlsfAllocOwns(tlsf_alloc * nonnull TlsfAlloc, array Data)
{ return nullarr; }

static void
TlsfAllocCaps(tlsf_alloc * nonnull TlsfAlloc, array CapsOut)
{
	ArrayCopy(
		CapsOut,
		ArrayT(&((alloc_caps){
			false,
			true,
			ALLOC_NEW
				| ALLOC_FREE
				| ALLOC_RESIZE
				| ALLOC_TRIM
				| ALLOC_RESET
				| ALLOC_DESTROY
				| ALLOC_OWNS
				| ALLOC_CAPS,
			1,
			TlsfAlloc->DefaultAlign,
			MASK(TLSF_LIMIT_EXP),
			STR("tlsf allocator")
		}))
	);
}

static array
TlsfAllocProc(
	void * nullable AllocData,
	alloc_op		Op,
	array			Data,
	usize			Size,
	usize			Align
)
{
	tlsf_alloc * nonnull TlsfAlloc = AssertNonnull(AllocData);

	switch (Op) {
		case ALLOC_NEW	 : return TlsfAllocNew(TlsfAlloc, Size, Align);
		case ALLOC_FREE	 : TlsfAllocFree(TlsfAlloc, Data); break;
		case ALLOC_RESIZE: return TlsfAllocResize(TlsfAlloc, Data, Size, Align);
		case ALLOC_TRIM	 : TlsfAllocTrim(TlsfAlloc); break;
		case ALLOC_RESET : TlsfAllocReset(TlsfAlloc); break;
		case ALLOC_DESTROY: TlsfAllocDestroy(TlsfAlloc); break;
		case ALLOC_OWNS	  : return TlsfAllocOwns(TlsfAlloc, Data);
		case ALLOC_CAPS	  : TlsfAllocCaps(TlsfAlloc, Data); break;
		default			  : break;
	}

	return nullarr;
}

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
