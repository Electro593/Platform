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
#include <util/alloc/fixed.h>
#include <util/array.h>
#include <util/basic.h>
#include <util/scalar.h>
#include <util/string.h>

static array
FixedAllocProc(
	void * nullable AllocData,
	alloc_op		Op,
	array			Data,
	usize			Size,
	usize			Align
)
{
	fixed_alloc * nonnull FixedAlloc = AssertNonnull(AllocData);

	switch (Op) {
		case ALLOC_CAPS:
			ArrayCopy(
				Data,
				ArrayT(&((alloc_caps){
					false,
					false,
					ALLOC_NEW,
					1,
					2 * alignof(void *),
					FixedAlloc->Backing.Size,
					STR("fixed allocator")
				}))
			);
			return nullarr;

		case ALLOC_NEW:
			if (Align) Align = RaiseToPow2(Align);
			else Align = 2 * alignof(void *);
			usize Base	= (usize) FixedAlloc->Backing.Data;
			usize Start = ALIGN_UP(Base + FixedAlloc->Used, Align);
			usize End	= Start + Size;
			if (Base + FixedAlloc->Backing.Size < End) return nullarr;
			FixedAlloc->Used = End - Base;
			return LArray(Size, (void *) Start);

		default: return nullarr;
	}
}

allocator
CreateFixedAllocator(array Array, fixed_alloc * nullable Metadata)
{
	if (!Array.Data || !Array.Size) return (allocator){};

	if (!Metadata) {
		Metadata = (fixed_alloc *) ALIGN_DOWN(
			(usize) Array.Data + Array.Size - sizeof(fixed_alloc),
			alignof(fixed_alloc)
		);
		if ((usize) Metadata <= (usize) Array.Data) return (allocator){};
		Array.Size = (usize) Metadata - (usize) Array.Data;
	}

	InitT(*Metadata, Array, 0);
	return (allocator){Metadata, FixedAllocProc};
}
