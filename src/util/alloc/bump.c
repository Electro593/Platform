/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "bump.h"

#include "../alloc.h"

#include <shared.h>
#include <util/alloc.h>
#include <util/array.h>
#include <util/basic.h>
#include <util/scalar.h>
#include <util/string.h>

#if INCLUDE_STATS
static bump_alloc_frame * nonnull
GetFrame(bump_alloc * nonnull BumpAlloc, array Data)
{
	auto Block = BumpAlloc->Last;
	while (!ArrayContains(LArray(Block->Capacity, Block->Data), Data))
		Block = AssertNonnull(Block->Prev);

	auto Frame = Block->LastFrame;
	while (
		Frame->Prev
		&& ArrayOwns(LArray(Block->Used, Block->Data), Frame)
		&& (usize) Data.Data + Data.Size <= (usize) Frame
	)
		Frame = AssertNonnull(Frame->Prev);

	return Frame;
}
#else
	#include <util/intrin.h>
#endif

static void
BumpAllocCaps(bump_alloc * nonnull BumpAlloc, array CapsOut)
{
	ArrayCopy(
		CapsOut,
		ArrayT(&((alloc_caps){
			false,
			BumpAlloc->Backing.Proc,
			ALLOC_NEW
				| ALLOC_FREE
				| ALLOC_RESIZE
				| ALLOC_FRAME
				| ALLOC_TRIM
				| ALLOC_RESET
				| ALLOC_DESTROY
				| ALLOC_CAPS
				| ALLOC_OWNS
#if INCLUDE_STATS
				| ALLOC_STATS
#endif
			,
			1,
			BumpAlloc->DefaultAlign,
			AllocCaps(BumpAlloc->Backing).MaxSize,
			STR("bump allocator")
		}))
	);
}

static array
BumpAllocNew(bump_alloc * nonnull BumpAlloc, usize Size, usize Align)
{
	auto  Block		= BumpAlloc->Last;
	usize BlockData = (usize) Block->Data;

	if (Align) Align = RaiseToPow2(Align);
	else Align = BumpAlloc->DefaultAlign;

	array Result =
		LArray(Size, (void *) ALIGN_UP(BlockData + Block->Used, Align));

	if (BlockData + Block->Capacity < (usize) Result.Data + Size) {
		array Data = AllocateFromBacking(
			BumpAlloc->Backing,
			MAX(Size, BumpAlloc->Last->Capacity),
			Align,
			sizeof(bump_alloc_block),
			alignof(bump_alloc_block),
			(void *) &Block
		);
		if (!Data.Data) return nullarr;

		InitT(
			*Block,
			.Data	  = AssertNonnull(Data.Data),
			.Prev	  = BumpAlloc->Last,
			.Capacity = Data.Size
		);
		BumpAlloc->Last = Block;
		Result.Data		= Data.Data;

#if INCLUDE_STATS
		BumpAlloc->Reserved += Data.Size + sizeof(bump_alloc_block);
		Block->LastFrame	 = Block->Prev->LastFrame;
#endif
	}

	Block->Used = (usize) Result.Data + Result.Size - (usize) Block->Data;

#if INCLUDE_STATS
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

#if INCLUDE_STATS
	auto Frame	 = GetFrame(BumpAlloc, Data);
	Frame->Used -= Data.Size;
	Frame->Allocations--;
#endif

	if ((usize) Data.Data + Data.Size == BlockData + Block->Used)
		Block->Used = (usize) Data.Data - BlockData;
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

	if (Align) Align = RaiseToPow2(Align);
	else Align = BumpAlloc->DefaultAlign;

	void *NewBase = (void *) ALIGN_UP((usize) Data.Data, Align);

	bool InPlace  = Data.Data;
	InPlace		 &= (usize) Data.Data + Data.Size == BlockData + Block->Used;
	InPlace		 &= (usize) NewBase + Size <= BlockData + Block->Capacity;

	if (InPlace) {
		array Result = LArray(Size, NewBase);
		ArrayCopy(Result, Data);
		Block->Used = (usize) Result.Data + Result.Size - BlockData;

#if INCLUDE_STATS
		auto Frame	 = GetFrame(BumpAlloc, Data);
		Frame->Used += Size - Data.Size;
#endif

		return Result;
	}

	array New = BumpAllocNew(BumpAlloc, Size, Align);
	if (New.Data) {
		if (Data.Data) ArrayCopy(New, Data);
		BumpAllocFree(BumpAlloc, Data);
	}
	return New;
}

static array
BumpAllocPush(bump_alloc * nonnull BumpAlloc)
{
#if INCLUDE_STATS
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
	return BumpAllocNew(
		BumpAlloc,
		sizeof(bump_alloc_frame),
		alignof(bump_alloc_frame)
	);
#endif
}

static void
FreeLastBlock(bump_alloc * nonnull BumpAlloc)
{
	auto  Block		= BumpAlloc->Last;
	usize BlockSize = Block->Capacity + sizeof(*Block);

#if INCLUDE_STATS
	BumpAlloc->Reserved -= BlockSize;
#endif

	auto Prev = Block->Prev;
	AllocFree(BumpAlloc->Backing, LArray(BlockSize, Block->Data));
	BumpAlloc->Last = AssertNonnull(Prev);
}

static void
BumpAllocPop(bump_alloc * nonnull BumpAlloc, array Data)
{
	Assert(!Data.Size);
	bump_alloc_frame * nonnull Frame = AssertNonnull(Data.Data);

	while (BumpAlloc->Last->Prev) {
		usize Base		= (usize) BumpAlloc->Last->Data;
		usize BlockSize = BumpAlloc->Last->Used;
		if (Base <= (usize) Frame && (usize) Frame <= Base + BlockSize) break;
		FreeLastBlock(BumpAlloc);
	}

	BumpAllocFree(BumpAlloc, ArrayT(Frame));

	auto  Block = BumpAlloc->Last;
	usize Base	= (usize) Block->Data;
	Assert(Base <= (usize) Frame && (usize) Frame <= Base + Block->Used);
	Block->Used = (usize) Frame - Base;

#if INCLUDE_STATS
	Block->LastFrame = AssertNonnull(Frame->Prev);
#endif
}

static void
BumpAllocTrim(bump_alloc * nonnull BumpAlloc)
{
	if (BumpAlloc->Last->Prev && !BumpAlloc->Last->Used)
		FreeLastBlock(BumpAlloc);
}

static void
BumpAllocReset(bump_alloc * nonnull BumpAlloc)
{
	while (BumpAlloc->Last->Prev) FreeLastBlock(BumpAlloc);
	auto Block = BumpAlloc->Last;
	Assert(Block == &BumpAlloc->FirstBlock);

	Block->Used		= 0;
	BumpAlloc->Last = Block;

#if INCLUDE_STATS
	Block->LastFrame = &BumpAlloc->FirstFrame;
	InitT(BumpAlloc->FirstFrame);
#endif
}

static void
BumpAllocDestroy(bump_alloc * nonnull BumpAlloc)
{
#if INCLUDE_STATS
	bump_alloc_frame * nullable Frame = BumpAlloc->Last->LastFrame;
	Assert(Frame == &BumpAlloc->FirstFrame);
	Assert(!Frame->Used);
#endif

	while (BumpAlloc->Last->Prev) FreeLastBlock(BumpAlloc);
	auto Block = BumpAlloc->Last;
	AllocFree(
		BumpAlloc->Backing,
		LArray(Block->Capacity + sizeof(*BumpAlloc), Block->Data)
	);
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
		if (Base <= Start && End <= Base + Block->Used) return Data;
		Block = Block->Prev;
	}

	return nullarr;
}

static void
BumpAllocStats(unused bump_alloc * nonnull BumpAlloc, array StatsOut)
{
#if INCLUDE_STATS
	bump_alloc_block * nullable Block = BumpAlloc->Last;
	bump_alloc_frame * nullable Frame = Block->LastFrame;

	alloc_stats Stats = {
		.Free			  = Block->Capacity - Block->Used,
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
	bump_alloc * nonnull BumpAlloc = AssertNonnull(AllocData);

	// TODO: Sanitizer

	switch (Op) {
		case ALLOC_NEW	 : return BumpAllocNew(BumpAlloc, Size, Align);
		case ALLOC_FREE	 : BumpAllocFree(BumpAlloc, Data); break;
		case ALLOC_RESIZE: return BumpAllocResize(BumpAlloc, Data, Size, Align);
		case ALLOC_PUSH	 : return BumpAllocPush(BumpAlloc);
		case ALLOC_POP	 : BumpAllocPop(BumpAlloc, Data); break;
		case ALLOC_TRIM	 : BumpAllocTrim(BumpAlloc); break;
		case ALLOC_RESET : BumpAllocReset(BumpAlloc); break;
		case ALLOC_DESTROY: BumpAllocDestroy(BumpAlloc); break;
		case ALLOC_OWNS	  : return BumpAllocOwns(BumpAlloc, Data);
		case ALLOC_CAPS	  : BumpAllocCaps(BumpAlloc, Data); break;
		case ALLOC_STATS  : BumpAllocStats(BumpAlloc, Data); break;
		default			  : Assert(false);
	}

	return nullarr;
}

allocator
CreateBumpAllocator(
	allocator Backing,
	usize	  InitialCapacity,
	usize	  DefaultAlign
)
{
	if (!DefaultAlign) DefaultAlign = 2 * alignof(void *);
	else DefaultAlign = RaiseToPow2(DefaultAlign);
	if (!InitialCapacity) InitialCapacity = 64 * 1024;

	bump_alloc * nullable BumpAlloc;

	array Data = AllocateFromBacking(
		Backing,
		InitialCapacity,
		0,
		sizeof(bump_alloc),
		alignof(bump_alloc),
		(void *) &BumpAlloc
	);
	if (!BumpAlloc) return (allocator){};

	auto Block = &BumpAlloc->FirstBlock;

	InitT(
		*BumpAlloc,
		.Backing	  = Backing,
		.Last		  = Block,
		.DefaultAlign = DefaultAlign
	);
	InitT(*Block, .Data = AssertNonnull(Data.Data), .Capacity = Data.Size);

#if INCLUDE_STATS
	Block->LastFrame	= &BumpAlloc->FirstFrame;
	BumpAlloc->Reserved = Data.Size + sizeof(bump_alloc);
#endif

	return (allocator){BumpAlloc, BumpAllocProc};
}
