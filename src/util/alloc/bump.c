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
#include <util/basic.h>
#include <util/scalar.h>

#ifdef _DEBUG
static bump_alloc_frame * nonnull
GetFrame(bump_alloc * nonnull BumpAlloc, array Data)
{
	auto Block = BumpAlloc->Last;
	while (!ArrayContains(LArray(Block->Capacity, Block->Data), Data))
		Block = AssertNonnull(Block->Prev);

	auto Frame = Block->LastFrame;
	while (
		Frame->Prev
		&& ArrayOwns(LArray(Block->Size, Block->Data), Frame)
		&& (usize) Data.Data + Data.Size <= (usize) Frame
	)
		Frame = AssertNonnull(Frame->Prev);

	return Frame;
}
#endif

static void
BumpAllocCaps(bump_alloc * nonnull BumpAlloc, array CapsOut)
{
	alloc_op Ops = ALLOC_ALL & ~ALLOC_STATS;
#ifdef _DEBUG
	Ops |= ALLOC_STATS;
#endif

	alloc_caps Caps = {false, true, Ops, BumpAlloc->DefaultAlign};
	ArrayCopy(CapsOut, ArrayT(&Caps));
}

static array
BumpAllocNew(bump_alloc * nonnull BumpAlloc, usize Size, usize Align)
{
	auto  Block		= BumpAlloc->Last;
	usize BlockData = (usize) Block->Data;

	if (Align) Align = AlignUpPow2(Align);
	else Align = BumpAlloc->DefaultAlign;

	array Result = {Size, (void *) ALIGN_UP(BlockData + Block->Size, Align)};

	if (BlockData + Block->Capacity < (usize) Result.Data + Size) {
		usize Capacity = AlignOsAllocSize(
			MAX(ALIGN_UP(Size, alignof(typeof(*Block))) + sizeof(*Block),
				BumpAlloc->Last->Capacity),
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
		Result.Data		= (void *) ALIGN_UP(BlockData, Align);

#ifdef _DEBUG
		BumpAlloc->Reserved += Capacity;
		Block->LastFrame	 = Block->Prev->LastFrame;
#endif
	}

	Block->Size = (usize) Result.Data + Result.Size - BlockData;

#ifdef _DEBUG
	auto Frame	 = Block->LastFrame;
	Frame->Used += Size;
	Frame->Allocations++;
	BumpAlloc->TotalAllocations++;
#endif

	return Result;
}

static void
BumpAllocFree(bump_alloc * nonnull BumpAlloc, array Data)
{
	auto  Block		= BumpAlloc->Last;
	usize BlockData = (usize) Block->Data;

	if (!Data.Data) return;

#ifdef _DEBUG
	auto Frame	 = GetFrame(BumpAlloc, Data);
	Frame->Used -= Data.Size;
	Frame->Allocations--;
#endif

	if ((usize) Data.Data + Data.Size == BlockData + Block->Size)
		Block->Size = (usize) Data.Data - BlockData;
}

static array
BumpAllocResize(
	bump_alloc * nonnull BumpAlloc,
	array				 Data,
	usize				 Size,
	usize				 Align
)
{
	auto  Block		= BumpAlloc->Last;
	usize BlockData = (usize) Block->Data;

	if (Align) Align = AlignUpPow2(Align);
	else Align = BumpAlloc->DefaultAlign;

	void *NewBase = (void *) ALIGN_UP((usize) Data.Data, Align);

	bool InPlace  = Data.Data;
	InPlace		 &= (usize) Data.Data + Data.Size == BlockData + Block->Size;
	InPlace		 &= (usize) NewBase + Size <= BlockData + Block->Capacity;

	if (InPlace) {
		array Result = LArray(Size, NewBase);
		ArrayCopy(Result, Data);
		Block->Size = (usize) Result.Data + Result.Size - BlockData;

#ifdef _DEBUG
		auto Frame	 = GetFrame(BumpAlloc, Data);
		Frame->Used += Size - Data.Size;
#endif

		return Result;
	}

	array New = BumpAllocNew(BumpAlloc, Size, Align);
	if (New.Data && Data.Data) ArrayCopy(New, Data);
	BumpAllocFree(BumpAlloc, Data);
	return New;
}

static array
BumpAllocPush(bump_alloc * nonnull BumpAlloc)
{
#ifdef _DEBUG
	bump_alloc_frame Frame = {.Prev = BumpAlloc->Last->LastFrame};

	auto LastFrameRef = &BumpAlloc->Last->LastFrame;
	*LastFrameRef	  = &Frame;
	array Result =
		BumpAllocNew(BumpAlloc, sizeof(Frame), alignof(typeof(Frame)));
	*LastFrameRef = AssertNonnull(Frame.Prev);
	if (!Result.Data) return nullarr;

	ArrayCopy(Result, ArrayT(&Frame));
	BumpAlloc->Last->LastFrame = AssertNonnull(Result.Data);
	BumpAlloc->TotalFrames++;
	return Result;
#else
	auto Block = BumpAlloc->Last;
	return EArray((void *) ((usize) Block->Data + Block->Size));
#endif
}

static void
FreeLastBlock(bump_alloc * nonnull BumpAlloc)
{
	auto  Block		= BumpAlloc->Last;
	usize BlockSize = Block->Capacity + sizeof(*Block);

#ifdef _DEBUG
	BumpAlloc->Reserved -= BlockSize;
#endif

	auto Prev = Block->Prev;
	OsFree(Block->Data, BlockSize);
	BumpAlloc->Last = AssertNonnull(Prev);
}

static void
BumpAllocPop(bump_alloc * nonnull BumpAlloc, array Data)
{
	Assert(!Data.Size);
	bump_alloc_frame * nonnull Frame = AssertNonnull(Data.Data);

#ifdef _DEBUG
	BumpAllocFree(BumpAlloc, ArrayT(Frame));
#endif

	while (BumpAlloc->Last->Prev) {
		usize Base		= (usize) BumpAlloc->Last->Data;
		usize BlockSize = BumpAlloc->Last->Size;
		if (Base <= (usize) Frame && (usize) Frame <= Base + BlockSize) break;
		FreeLastBlock(BumpAlloc);
	}

	auto  Block = BumpAlloc->Last;
	usize Base	= (usize) Block->Data;
	Assert(Base <= (usize) Frame && (usize) Frame <= Base + Block->Size);
	Block->Size = (usize) Frame - Base;

#ifdef _DEBUG
	Block->LastFrame = AssertNonnull(Frame->Prev);
#endif
}

static void
BumpAllocReset(bump_alloc * nonnull BumpAlloc)
{
	while (BumpAlloc->Last->Prev) FreeLastBlock(BumpAlloc);
	auto Block = BumpAlloc->Last;
	Assert(Block == &BumpAlloc->FirstBlock);

	Block->Size		= 0;
	BumpAlloc->Last = Block;

#ifdef _DEBUG
	Block->LastFrame = &BumpAlloc->FirstFrame;
	InitT(BumpAlloc->FirstFrame);
#endif
}

static void
BumpAllocDestroy(bump_alloc * nonnull BumpAlloc)
{
#ifdef _DEBUG
	bump_alloc_frame * nullable Frame = BumpAlloc->Last->LastFrame;
	Assert(Frame == &BumpAlloc->FirstFrame);
	Assert(!Frame->Used);
#endif

	while (BumpAlloc->Last->Prev) FreeLastBlock(BumpAlloc);
	auto Block = BumpAlloc->Last;
	OsFree(Block->Data, Block->Capacity + sizeof(*BumpAlloc));
}

static array
BumpAllocOwns(bump_alloc * nonnull BumpAlloc, array Data)
{
	if (!Data.Data) return Data;
	usize Start = (usize) Data.Data;
	usize End	= Start + Data.Size;

	bump_alloc_block * nullable Block = BumpAlloc->Last;
	while (Block) {
		usize Base = (usize) Block->Data;
		if (Base <= Start && End <= Base + Block->Size) return Data;
		Block = Block->Prev;
	}

	return nullarr;
}

static void
BumpAllocStats(unused bump_alloc * nonnull BumpAlloc, array StatsOut)
{
#ifdef _DEBUG
	bump_alloc_block * nullable Block = BumpAlloc->Last;
	bump_alloc_frame * nullable Frame = Block->LastFrame;

	alloc_stats Stats = {
		.Free			  = Block->Capacity - Block->Size,
		.Reserved		  = BumpAlloc->Reserved,
		.TotalAllocations = BumpAlloc->TotalAllocations,
		.TotalFrames	  = BumpAlloc->TotalFrames,
	};

	while (Frame) {
		Stats.Used				 += Frame->Used;
		Stats.CurrentAllocations += Frame->Allocations;
		Stats.CurrentFrames++;
		Frame = Frame->Prev;
	}
	Stats.CurrentFrames--;

	ArrayCopy(StatsOut, ArrayT(&Stats));
#else
	MemSet(AssertNonnull(StatsOut.Data), -1, StatsOut.Size);
#endif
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
	bump_alloc * nonnull BumpAlloc = AssertNonnull(AllocData);

	// TODO: Sanitizer

	switch (Op) {
		case ALLOC_CAPS	 : BumpAllocCaps(BumpAlloc, Data); break;
		case ALLOC_NEW	 : return BumpAllocNew(BumpAlloc, Size, Align);
		case ALLOC_FREE	 : BumpAllocFree(BumpAlloc, Data); break;
		case ALLOC_RESIZE: return BumpAllocResize(BumpAlloc, Data, Size, Align);
		case ALLOC_PUSH	 : return BumpAllocPush(BumpAlloc);
		case ALLOC_POP	 : BumpAllocPop(BumpAlloc, Data); break;
		case ALLOC_RESET : BumpAllocReset(BumpAlloc); break;
		case ALLOC_DESTROY: BumpAllocDestroy(BumpAlloc); break;
		case ALLOC_OWNS	  : return BumpAllocOwns(BumpAlloc, Data);
		case ALLOC_STATS  : BumpAllocStats(BumpAlloc, Data); break;
		default			  : Assert(false);
	}

	return nullarr;
}

allocator
CreateBumpAllocator(usize InitialCapacity, usize DefaultAlign)
{
	if (!DefaultAlign) DefaultAlign = (2 << SIZE_ALIGN_EXP);
	else DefaultAlign = AlignUpPow2(DefaultAlign);

	InitialCapacity = AlignOsAllocSize(
		MAX(InitialCapacity, sizeof(bump_alloc)),
		DefaultAlign
	);

	allocator Allocator = {.Proc = BumpAllocProc};

	void *Data = OsAlloc(InitialCapacity);
	if (!Data) return Allocator;

	bump_alloc *BumpAlloc = (bump_alloc *) ((u08 *) Data + InitialCapacity) - 1;
	auto		Block	  = &BumpAlloc->FirstBlock;

	InitT(*BumpAlloc, .Last = Block, .DefaultAlign = DefaultAlign);
	InitT(*Block, .Data = Data, .Capacity = (usize) BumpAlloc - (usize) Data);

#ifdef _DEBUG
	Block->LastFrame	= &BumpAlloc->FirstFrame;
	BumpAlloc->Reserved = InitialCapacity;
#endif

	Allocator.Data = BumpAlloc;
	return Allocator;
}
