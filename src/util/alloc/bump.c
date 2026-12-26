/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "bump.h"

#include <os.h>
#include <shared.h>
#include <util/alloc.h>
#include <util/array.h>
#include <util/intrin.h>
#include <util/scalar.h>

static array
BumpAllocNew(bump_alloc *BumpAlloc, usize Size, usize Align)
{
	bump_alloc_block *Block		= BumpAlloc->Last;
	usize			  BlockData = (usize) Block->Data;

	array Result = {Size, (void *) ALIGN_UP(BlockData + Block->Size, Align)};

	if (BlockData + Block->Capacity < (usize) Result.Data + Size) {
		usize MetaSize = ALIGN_UP(sizeof(*Block), Align);
		usize Capacity = AlignOsAllocSize(
			MAX(Size + MetaSize, BumpAlloc->Last->Capacity),
			Align
		);

		BlockData = (usize) OsAlloc(Capacity);
		if (!BlockData) return nullarr;

		Block  = (bump_alloc_block *) (BlockData + Capacity) - 1;
		*Block = (bump_alloc_block){
			.Data	  = (void *) BlockData,
			.Prev	  = BumpAlloc->Last,
			.Capacity = (usize) Block - (usize) BlockData
		};
		BumpAlloc->Last = Block;
		Result.Data		= Block->Data;
	}

	Block->Size = (usize) Result.Data + Result.Size - BlockData;
#ifdef _DEBUG
	Block->Used += Size;
	Block->CurrentAllocations++;
	BumpAlloc->TotalAllocations++;
#endif
	return Result;
}

static void
BumpAllocFree(bump_alloc *BumpAlloc, array Data)
{
	bump_alloc_block *Block		= BumpAlloc->Last;
	usize			  BlockData = (usize) Block->Data;

	if (!Data.Data) return;

#ifdef _DEBUG
	Block->Used -= Data.Size;
	Block->CurrentAllocations--;
#endif

	if ((usize) Data.Data + Data.Size == BlockData + Block->Size)
		Block->Size = (usize) Data.Data - BlockData;
}

static array
BumpAllocResize(bump_alloc *BumpAlloc, array Data, usize Size, usize Align)
{
	bump_alloc_block *Block		= BumpAlloc->Last;
	usize			  BlockData = (usize) Block->Data;

	void *NewBase = (void *) ALIGN_UP((usize) Data.Data, Align);

	bool InPlace  = Data.Data;
	InPlace		 &= (usize) Data.Data + Data.Size == BlockData + Block->Size;
	InPlace		 &= (usize) NewBase + Size <= BlockData + Block->Capacity;

	if (InPlace) {
		array Result = (array){Size, NewBase};
		CopyArray(Result, Data);
		Block->Size = (usize) Result.Data + Result.Size - BlockData;
#ifdef _DEBUG
		Block->Used += Size - Data.Size;
#endif
		return Result;
	}

	array New = BumpAllocNew(BumpAlloc, Size, Align);
	if (New.Data && Data.Data) CopyArray(New, Data);
	BumpAllocFree(BumpAlloc, Data);
	return New;
}

array
BumpAllocProc(
	void * nullable AllocData,
	alloc_op		Op,
	array			Data,
	usize			Size,
	usize			Align
)
{
	if (!AllocData) return nullarr;
	bump_alloc *BumpAlloc = AllocData;
	if (Align) Align = AlignUpPow2(Align);
	else Align = BumpAlloc->DefaultAlign;
	bump_alloc_block *Block = BumpAlloc->Last;

	// TODO: Sanitizer

	switch (Op) {
		case ALLOC_CAPS:
#ifdef _DEBUG
			alloc_op Ops = ALLOC_ALL;
#else
			alloc_op Ops = ALLOC_ALL & ~ALLOC_STATS;
#endif
			MemCpy(
				AssertNonnull(Data.Data),
				&(alloc_caps){false, true, Ops, BumpAlloc->DefaultAlign},
				Data.Size
			);
			break;

		case ALLOC_NEW	 : return BumpAllocNew(BumpAlloc, Size, Align);
		case ALLOC_RESIZE: return BumpAllocResize(BumpAlloc, Data, Size, Align);
		case ALLOC_FREE	 : BumpAllocFree(BumpAlloc, Data); break;

		case ALLOC_FRAME : {
			if (!Data.Data) {
#ifdef _DEBUG
				bump_alloc_frame Frame	= {Block->CurrentAllocations};
				array			 Result = BumpAllocNew(
					BumpAlloc,
					sizeof(Frame),
					alignof(typeof(Frame))
				);
				CopyArray(Result, ArrayT(&Frame));
				return Result;
#else
				return EArray((void *) ((usize) Block->Data + Block->Size));
#endif
			}

			usize Start = (usize) Data.Data;
#ifdef _DEBUG
			bump_alloc_frame *Frame = (void *) Data.Data;
			Assert(Data.Size == sizeof(*Frame));
			usize End = Start + sizeof(*Frame);
#else
			usize End = Start;
#endif

			while (Block->Prev) {
				usize Base = (usize) Block->Data;
				if (Base <= Start && End <= Base + Block->Size) break;
				bump_alloc_block *Prev = Block->Prev;
				OsFree(Block->Data, Block->Capacity + sizeof(*Block));
				BumpAlloc->Last = Block = Prev;
			}
			usize Base = (usize) Block->Data;
			Assert(Base <= Start && End <= Base + Block->Size);
#ifdef _DEBUG
			Block->CurrentAllocations = Frame->CurrentAllocations;
#endif
			Block->Size = Start - Base;
		} break;

		case ALLOC_RESET: {
			while (Block->Prev) {
				bump_alloc_block *Prev = Block->Prev;
				OsFree(Block->Data, Block->Capacity + sizeof(*Block));
				Block = Prev;
			}
#ifdef _DEBUG
			Block->Used				  = 0;
			Block->CurrentAllocations = 0;
#endif
			Block->Size		= 0;
			BumpAlloc->Last = Block;
		} break;

		case ALLOC_DESTROY: {
			while (Block->Prev) {
				bump_alloc_block *Prev = Block->Prev;
				OsFree(Block->Data, Block->Capacity + sizeof(*Block));
				Block = Prev;
			}
			OsFree(
				Block->Data,
				Block->Capacity + sizeof(*Block) + sizeof(*BumpAlloc)
			);
		} break;

		case ALLOC_OWNS: {
			if (!Data.Data) break;
			usize Start = (usize) Data.Data;
			usize End	= (usize) Data.Data + Data.Size;
			while (Block) {
				usize Base = (usize) Block->Data;
				if (Base <= Start && End <= Base + Block->Size) return Data;
				Block = Block->Prev;
			}
		} break;

		case ALLOC_STATS: {
#ifdef _DEBUG
			alloc_stats Stats	   = {};
			Stats.TotalAllocations = BumpAlloc->TotalAllocations;
			Stats.Free			   = Block->Capacity - Block->Size;
			Stats.Reserved		   = sizeof(*BumpAlloc);
			while (Block) {
				Stats.Used				 += Block->Used;
				Stats.Reserved			 += Block->Capacity + sizeof(*Block);
				Stats.CurrentAllocations += Block->CurrentAllocations;
				Block					  = Block->Prev;
			}
			MemCpy(AssertNonnull(Data.Data), &Stats, Data.Size);
#else
			MemSet(AssertNonnull(Data.Data), -1, Data.Size);
#endif
		} break;

		default: Assert(false);
	}

	return nullarr;
}

allocator
CreateBumpAllocator(usize InitialCapacity, usize DefaultAlign)
{
	if (!DefaultAlign) DefaultAlign = (2 << SIZE_ALIGN_EXP);
	else DefaultAlign = AlignUpPow2(DefaultAlign);

	usize MetaSize = sizeof(bump_alloc_block) + sizeof(bump_alloc);
	InitialCapacity =
		AlignOsAllocSize(MAX(InitialCapacity, MetaSize), DefaultAlign);

	allocator Allocator = {.Proc = BumpAllocProc};

	void *Data = OsAlloc(InitialCapacity);
	if (!Data) return Allocator;

	bump_alloc_block *Block =
		(bump_alloc_block *) ((u08 *) Data + InitialCapacity) - 1;
	bump_alloc *BumpAlloc = (bump_alloc *) Block - 1;

	*Block = (bump_alloc_block){
		.Data	  = Data,
		.Capacity = (usize) BumpAlloc - (usize) Data
	};
	*BumpAlloc = (bump_alloc){.Last = Block, .DefaultAlign = DefaultAlign};

	Allocator.Data = BumpAlloc;
	return Allocator;
}
