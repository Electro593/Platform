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
#include <util/intrin.h>
#include <util/scalar.h>
#include <util/string.h>

static void
TlsfMapping(usize Size, usize *Fl, usize *Sl)
{
	*Fl = Log2(Size);
	*Sl = (Size ^ ((usize) 1 << *Fl)) >> (*Fl - TLSF_SLI_EXP);
}

static tlsf_block_header *
TlsfNextPhys(tlsf_block_header *Header)
{ return (void *) ((u08 *) Header + (Header->Meta & TLSF_META_SIZE)); }

static tlsf_free_block *
TlsfBlockHeaderToFreeBlock(tlsf_block_header *Header)
{ return (void *) ((u08 *) Header - offsetof(tlsf_free_block, Header)); }

static tlsf_free_block *
TlsfSplit(tlsf_free_block *Block, usize Size)
{
	usize BlockSize = Block->Header.Meta & TLSF_META_SIZE;
	Assert(BlockSize >= Size + TLSF_MBS);
	auto Split = (tlsf_free_block *) ((usize) Block + Size);

	Split->Header.Meta	= (BlockSize - Size + TLSF_MBS) | TLSF_META_FREE;
	Block->Header.Meta &= ~TLSF_META_SIZE;
	Block->Header.Meta |= Size;

	Split->Next = Block->Next;
	if (Split->Next) Split->Next->Prev = Split;
	Split->Prev = Block;
	Block->Next = Split;

	auto Next		= TlsfBlockHeaderToFreeBlock(TlsfNextPhys(&Split->Header));
	Next->PrevPhys	= &Split->Header;
	Split->PrevPhys = &Block->Header;

	return Split;
}

static void
TlsfInsert(tlsf_alloc *Tlsf, tlsf_free_block *Block, usize Fl, usize Sl)
{
	Assert(!((Block->Header.Meta & TLSF_META_SIZE) & (TLSF_ALIGN - 1)));
	Block->Next = Tlsf->Blocks[Fl][Sl];
	if (Block->Next) {
		Block->Next->Prev = Block;
	} else {
		Tlsf->SlBitmaps[Fl] |= (usize) 1 << Sl;
		Tlsf->FlBitmap		|= (usize) 1 << Fl;
	}
	Block->Prev			 = nullptr;
	Tlsf->Blocks[Fl][Sl] = Block;
}

static void
TlsfRemove(tlsf_alloc *Tlsf, tlsf_free_block *Block, usize Fl, usize Sl)
{
	if (Block->Next) {
		Block->Next->Prev = Block->Prev;
	} else {
		Tlsf->SlBitmaps[Fl] ^= (usize) 1 << Sl;
		if (!Tlsf->SlBitmaps[Fl]) Tlsf->FlBitmap ^= (usize) 1 << Fl;
	}
	if (Block->Prev) Block->Prev->Next = Block->Next;
	else Tlsf->Blocks[Fl][Sl] = Block->Next;
}

static tlsf_free_block *
TlsfInitPool(
	tlsf_alloc *Tlsf,
	tlsf_pool  *Pool,
	array		Data,
	usize	   *Fl,
	usize	   *Sl
)
{
	tlsf_free_block *First = Data.Data;
	InitT(*First, .Header = {Data.Size | TLSF_META_FREE});

	auto Last = TlsfBlockHeaderToFreeBlock(&Pool->Sentinel);
	InitT(
		*Last,
		.PrevPhys = &First->Header,
		.Header	  = {sizeof(tlsf_pool) | TLSF_META_POOL}
	);

	Pool->Next		= Tlsf->Pool.Next;
	Tlsf->Pool.Next = Pool;

	TlsfMapping(Data.Size, Fl, Sl);
	TlsfInsert(Tlsf, First, *Fl, *Sl);

	return First;
}

static tlsf_free_block *
TlsfAllocatePool(tlsf_alloc *Tlsf, usize Size, usize *Fl, usize *Sl)
{
	tlsf_pool *Pool;
	array	   Data = AllocateFromBacking(
		Tlsf->Backing,
		Max(Tlsf->PoolCapacity, Size),
		TLSF_ALIGN,
		sizeof(tlsf_pool),
		alignof(tlsf_pool),
		(void *) &Pool
	);
	if (!Data.Data) return nullptr;
	return TlsfInitPool(Tlsf, Pool, Data, Fl, Sl);
}

static tlsf_free_block *
TlsfSearchSuitableBlock(tlsf_alloc *Tlsf, usize Size, usize *Fl, usize *Sl)
{
	TlsfMapping(Size, Fl, Sl);
	auto *Block = Tlsf->Blocks[*Fl][*Sl];
	if (Block) return Block;

	*Fl = IntrinCountLeadingZeroes(Tlsf->FlBitmap, TLSF_FLI);
	if (*Fl < TLSF_FLI) {
		*Sl = IntrinCountLeadingZeroes(Tlsf->SlBitmaps[*Fl], TLSF_SLI_EXP);
		if (*Sl < TLSF_SLI_EXP) return Tlsf->Blocks[*Fl][*Sl];
	}

	return TlsfAllocatePool(Tlsf, Size, Fl, Sl);
}

static array
TlsfAllocNew(tlsf_alloc *Tlsf, usize Size, usize Align)
{
	Align = Max(Align, TLSF_ALIGN);
	usize Fl, Sl, BlockSize;

	BlockSize = Max(Size + sizeof(tlsf_block_header), TLSF_MBS);
	BlockSize = ALIGN_UP(BlockSize, TLSF_ALIGN);
	if (Align > TLSF_ALIGN) BlockSize += TLSF_MBS + Align - TLSF_ALIGN;

	auto Block = TlsfSearchSuitableBlock(Tlsf, BlockSize, &Fl, &Sl);
	if (!Block) return nullarr;
	TlsfRemove(Tlsf, Block, Fl, Sl);

	if (Align > TLSF_ALIGN) {
		usize Base	= (usize) (&Block->Header + 1);
		auto  Split = TlsfSplit(Block, ALIGN_UP(Base + TLSF_MBS, Align) - Base);
		TlsfMapping(Block->Header.Meta & TLSF_META_SIZE, &Fl, &Sl);
		TlsfInsert(Tlsf, Block, Fl, Sl);
		Block = Split;
	}

	if ((Block->Header.Meta & TLSF_META_SIZE) >= BlockSize + TLSF_MBS) {
		auto Split = TlsfSplit(Block, BlockSize);
		TlsfMapping(Split->Header.Meta & TLSF_META_SIZE, &Fl, &Sl);
		TlsfInsert(Tlsf, Split, Fl, Sl);
	}

	Block->Header.Meta ^= TLSF_META_FREE;
	return LArray(Size, &Block->Header + 1);
}

static void
TlsfAllocFree(tlsf_alloc *TlsfAlloc, array Data)
{ }

static array
TlsfAllocResize(tlsf_alloc *TlsfAlloc, array Data, usize Size, usize Align)
{ return nullarr; }

static void
TlsfAllocTrim(tlsf_alloc *TlsfAlloc)
{ }

static void
TlsfAllocReset(tlsf_alloc *TlsfAlloc)
{ }

static void
TlsfAllocDestroy(tlsf_alloc *TlsfAlloc)
{ }

static array
TlsfAllocOwns(tlsf_alloc *TlsfAlloc, array Data)
{ return nullarr; }

static void
TlsfAllocCaps(tlsf_alloc *TlsfAlloc, array CapsOut)
{
	ArrayCopy(
		CapsOut,
		ArrayT(&((alloc_caps){
			false,
			true,
			ALLOC_NEW
				// | ALLOC_FREE
				// | ALLOC_RESIZE
				// | ALLOC_TRIM
				// | ALLOC_RESET
				// | ALLOC_DESTROY
				// | ALLOC_OWNS
				| ALLOC_CAPS,
			4,
			TLSF_ALIGN,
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
	tlsf_alloc *TlsfAlloc = AssertNonnull(AllocData);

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
CreateTlsfAllocator(allocator Backing, usize InitialCapacity)
{
	if (!InitialCapacity) InitialCapacity = 1024 * 1024;

	tlsf_alloc *Tlsf;
	array		Data = AllocateFromBacking(
		Backing,
		ALIGN_UP(InitialCapacity, TLSF_ALIGN),
		TLSF_ALIGN,
		sizeof(tlsf_alloc),
		alignof(tlsf_alloc),
		(void *) &Tlsf
	);
	if (!Tlsf) return (allocator){};

	Tlsf->Backing	   = Backing;
	Tlsf->PoolCapacity = Data.Size + sizeof(tlsf_alloc);
	Tlsf->FlBitmap	   = 0;
	for (usize I = 0; I < TLSF_FLI; I++) Tlsf->SlBitmaps[I] = 0;

	unused usize Fl, Sl;
	TlsfInitPool(Tlsf, &Tlsf->Pool, Data, &Fl, &Sl);

	return (allocator){Tlsf, TlsfAllocProc};
}
