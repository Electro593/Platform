/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "alloc.h"

#include <platform/platform.h>
#include <shared.h>
#include <util/alloc.h>
#include <util/array.h>
#include <util/context.h>
#include <util/intrin.h>

alloc_caps
AllocCaps(allocator Allocator)
{
	alloc_caps Caps = {};
	array	   Arr	= {sizeof(Caps), (u08 *) &Caps};
	Allocator.Proc(Allocator.Data, ALLOC_CAPS, Arr, 0, 0);
	return Caps;
}

array
AllocNew(allocator Allocator, usize Size, usize Align)
{ return Allocator.Proc(Allocator.Data, ALLOC_NEW, nullarr, Size, Align); }

array
AllocResize(allocator Allocator, array Data, usize Size, usize Align)
{
	array New = Allocator.Proc(Allocator.Data, ALLOC_RESIZE, Data, Size, Align);
	if (New.Data) return New;

	New = AllocNew(Allocator, Size, Align);
	if (New.Data && Data.Data) CopyArray(New, Data);
	AllocFree(Allocator, Data);
	return New;
}

void
AllocFree(allocator Allocator, array Data)
{ Allocator.Proc(Allocator.Data, ALLOC_FREE, Data, 0, 0); }

alloc_frame * nullable
AllocPush(allocator Allocator)
{ return Allocator.Proc(Allocator.Data, ALLOC_FRAME, nullarr, 0, 0).Data; }

void
AllocPop(allocator Allocator, alloc_frame * nullable Frame)
{
	if (!Frame) return;
	array Arr = {0, (void *) Frame};
	Allocator.Proc(Allocator.Data, ALLOC_FRAME, Arr, 0, 0);
}

void
AllocReset(allocator Allocator)
{ Allocator.Proc(Allocator.Data, ALLOC_RESET, nullarr, 0, 0); }

void
AllocDestroy(allocator Allocator)
{ Allocator.Proc(Allocator.Data, ALLOC_DESTROY, nullarr, 0, 0); }

bool
AllocOwns(allocator Allocator, array Data)
{ return Allocator.Proc(Allocator.Data, ALLOC_OWNS, Data, 0, 0).Data; }

alloc_stats
AllocStats(allocator Allocator)
{
	alloc_stats Stats = {};
	array		Arr	  = {sizeof(Stats), (u08 *) &Stats};
	Allocator.Proc(Allocator.Data, ALLOC_STATS, Arr, 0, 0);
	return Stats;
}

array
Alloc(usize Size)
{ return AllocNew(GetContext()->Allocator, Size, 0); }

array
AllocAligned(usize Size, usize Align)
{ return AllocNew(GetContext()->Allocator, Size, Align); }

bool
Realloc(array * nonnull Data, usize Size)
{
	*Data = AllocResize(GetContext()->Allocator, *Data, Size, 0);
	return Data->Data;
}

bool
ReallocAligned(array * nonnull Data, usize Size, usize Align)
{
	*Data = AllocResize(GetContext()->Allocator, *Data, Size, Align);
	return Data->Data;
}

void
Free(array * nonnull Data)
{
	AllocFree(GetContext()->Allocator, *Data);
	*Data = nullarr;
}

array
AllocTemp(usize Size)
{ return AllocNew(GetContext()->TempAllocator, Size, 0); }

array
AllocTempAligned(usize Size, usize Align)
{ return AllocNew(GetContext()->TempAllocator, Size, Align); }

alloc_frame * nullable
PushTemp()
{ return AllocPush(GetContext()->TempAllocator); }

void
PopTemp(alloc_frame * nullable * nonnull Frame)
{
	AllocPop(GetContext()->TempAllocator, *Frame);
	*Frame = nullptr;
}

void
ResetTemp()
{ AllocReset(GetContext()->TempAllocator); }

static usize
AlignPow2(usize Align)
{
	if (Align <= 1) return 1;
	usize Pow2 = IntrinBitScanReverse(Align - 1) + 1;
	return (usize) 1 << Pow2;
}

static usize
AlignCapacity(usize Capacity, usize Align)
{
	usize PageSize = Platform_GetPageSize();
	if (Align < PageSize) Align = PageSize;
	return ALIGN_UP(Capacity + Align - PageSize, Align);
}

static array
BumpAllocNew(bump_alloc *BumpAlloc, usize Size, usize Align)
{
	bump_alloc_block *Block		= BumpAlloc->Last;
	usize			  BlockData = (usize) Block->Data;

	array Result = {Size, (void *) ALIGN_UP(BlockData + Block->Size, Align)};

	if (BlockData + Block->Capacity < (usize) Result.Data + Size) {
		usize MetaSize = ALIGN_UP(sizeof(*Block), Align);
		usize Capacity = AlignCapacity(
			MAX(Size + MetaSize, BumpAlloc->Last->Capacity),
			Align
		);

		BlockData = (usize) Platform_AllocateMemory(Capacity);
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
#if defined(_DEBUG)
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
	if ((usize) Data.Data + Data.Size != BlockData + Block->Size) return;

	Block->Size = (usize) Data.Data - BlockData;
}

static array
BumpAllocResize(bump_alloc *BumpAlloc, array Data, usize Size, usize Align)
{
	bump_alloc_block *Block		= BumpAlloc->Last;
	usize			  BlockData = (usize) Block->Data;

	void *NewBase = (void *) ALIGN_UP((usize) Data.Data, Align);

	bool InPlace  = Data.Data;
	InPlace		 |= (usize) Data.Data + Data.Size != BlockData + Block->Size;
	InPlace		 |= (usize) NewBase + Size > BlockData + Block->Capacity;

	if (InPlace) {
		array Result = (array){Size, NewBase};
		CopyArray(Result, Data);
		Block->Size = (usize) Result.Data + Result.Size - BlockData;
		return Result;
	}

	array New = BumpAllocNew(BumpAlloc, Size, Align);
	if (New.Data && Data.Data) CopyArray(New, Data);
	BumpAllocFree(BumpAlloc, Data);
	return New;
}

static array
BumpAllocator(
	void * nullable AllocData,
	alloc_op		Op,
	array			Data,
	usize			Size,
	usize			Align
)
{
	if (!AllocData) return nullarr;
	bump_alloc *BumpAlloc = AllocData;
	if (Align) Align = AlignPow2(Align);
	else Align = BumpAlloc->DefaultAlign;
	bump_alloc_block *Block = BumpAlloc->Last;

	// TODO: Sanitizer

	switch (Op) {
		case ALLOC_CAPS:
			MemCpy(
				AssertNonnull(Data.Data),
				&(alloc_caps){false, true, ALLOC_ALL, BumpAlloc->DefaultAlign},
				Data.Size
			);
			break;

		case ALLOC_NEW	 : return BumpAllocNew(BumpAlloc, Size, Align);
		case ALLOC_RESIZE: return BumpAllocResize(BumpAlloc, Data, Size, Align);
		case ALLOC_FREE	 : BumpAllocFree(BumpAlloc, Data); break;

		case ALLOC_FRAME : {
			if (!Data.Data) {
#if defined(_DEBUG)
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
#if defined(_DEBUG)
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
				Platform_FreeMemory(
					Block->Data,
					Block->Capacity + sizeof(*Block)
				);
				BumpAlloc->Last = Block = Prev;
			}
			usize Base = (usize) Block->Data;
			Assert(Base <= Start && End <= Base + Block->Size);
#if defined(_DEBUG)
			Block->CurrentAllocations = Frame->CurrentAllocations;
#endif
			Block->Size = Start - Base;
		} break;

		case ALLOC_RESET: {
			while (Block->Prev) {
				bump_alloc_block *Prev = Block->Prev;
				Platform_FreeMemory(
					Block->Data,
					Block->Capacity + sizeof(*Block)
				);
				Block = Prev;
			}
#if defined(_DEBUG)
			Block->CurrentAllocations = 0;
#endif
			Block->Size		= 0;
			BumpAlloc->Last = Block;
		} break;

		case ALLOC_DESTROY: {
			while (Block->Prev) {
				bump_alloc_block *Prev = Block->Prev;
				Platform_FreeMemory(
					Block->Data,
					Block->Capacity + sizeof(*Block)
				);
				Block = Prev;
			}
			Platform_FreeMemory(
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
#if defined(_DEBUG)
			alloc_stats Stats	   = {};
			Stats.TotalAllocations = BumpAlloc->TotalAllocations;
			Stats.Free			   = Block->Capacity - Block->Size;
			while (Block) {
				Stats.Used				 += Block->Size;
				Stats.Reserved			 += Block->Capacity + sizeof(*Block);
				Stats.CurrentAllocations += Block->CurrentAllocations;
				Block					  = Block->Prev;
			}
			MemCpy(AssertNonnull(Data.Data), &Stats, Data.Size);
#else
			MemSet(AssertNonnull(Data.Data), -1, Data.Size);
#endif
		} break;

		default: break;
	}

	return nullarr;
}

allocator
CreateBumpAllocator(usize InitialCapacity, usize DefaultAlign)
{
	if (!DefaultAlign) DefaultAlign = (2 << SIZE_ALIGN_EXP);
	else DefaultAlign = AlignPow2(DefaultAlign);

	usize MetaSize = sizeof(bump_alloc_block) + sizeof(bump_alloc);
	InitialCapacity =
		AlignCapacity(MAX(InitialCapacity, MetaSize), DefaultAlign);

	allocator Allocator = {.Proc = BumpAllocator};

	void *Data = Platform_AllocateMemory(InitialCapacity);
	if (!Data) return Allocator;

	bump_alloc_block *Block =
		(bump_alloc_block *) ((u08 *) Data + InitialCapacity) - 1;
	bump_alloc *BumpAlloc = (bump_alloc *) Block - 1;

	*Block = (bump_alloc_block){.Capacity = (usize) BumpAlloc - (usize) Data};
	*BumpAlloc = (bump_alloc){.Last = Block, .DefaultAlign = DefaultAlign};

	Allocator.Data = BumpAlloc;
	return Allocator;
}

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
	else DefaultAlign = AlignPow2(DefaultAlign);

	usize PageSize	= Platform_GetPageSize();
	InitialCapacity = ALIGN_UP(InitialCapacity, PageSize);
	return (allocator){nullptr, BlockAllocator};
}
