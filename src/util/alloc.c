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
	alloc_caps Caps;
	array	   Arr = {sizeof(Caps), (u08 *) &Caps};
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

bool
AllocOwns(allocator Allocator, array Data)
{ return Allocator.Proc(Allocator.Data, ALLOC_OWNS, Data, 0, 0).Data; }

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
BumpAllocator(
	void * nullable AllocData,
	alloc_op		Op,
	array			Data,
	usize			Size,
	usize			Align
)
{
	if (!AllocData) return nullarr;
	bump_alloc_block *First		= AllocData;
	bump_alloc		 *BumpAlloc = (void *) (First + 1);
	bump_alloc_block *Block		= BumpAlloc->Last;
	if (Align) Align = AlignPow2(Align);
	else Align = BumpAlloc->DefaultAlign;

	// TODO: Sanitizer

	switch (Op) {
		case ALLOC_CAPS: {
			MemCpy(
				AssertNonnull(Data.Data),
				&(alloc_caps){false, ALLOC_ALL, BumpAlloc->DefaultAlign},
				Data.Size
			);
			break;
		}

		case ALLOC_NEW: {
			array Result = {
				Size,
				(void *) ALIGN_UP((usize) Block + Block->Size, Align)
			};
			usize FreeSize =
				(usize) Block + Block->Capacity - (usize) Result.Data;
			if (FreeSize < Size) {
				usize Capacity = AlignCapacity(
					MAX(Size + sizeof(*Block), BumpAlloc->Last->Capacity),
					Align
				);
				Block = Platform_AllocateMemory(Capacity);
				if (!Block) break;
				*Block = (bump_alloc_block){
					BumpAlloc->Last,
					sizeof(*Block),
					Capacity
				};
				BumpAlloc->Last = Block;
				Result.Data		= (void *) ALIGN_UP((usize) (Block + 1), Align);
			}
			Block->Size = (usize) Result.Data + Result.Size - (usize) Block;
			return Result;
		}

		case ALLOC_RESIZE: {
			void *NewBase = (void *) ALIGN_UP((usize) Data.Data, Align);
			if (!Data.Data) break;
			if ((usize) Data.Data + Data.Size != (usize) Block + Block->Size)
				break;
			if ((usize) NewBase + Size > (usize) Block + Block->Capacity) break;

			array Resized = (array){Size, NewBase};
			CopyArray(Resized, Data);
			return Resized;
		}

		case ALLOC_FREE: {
			if (!Data.Data) break;
			if ((usize) Data.Data + Data.Size != (usize) Block + Block->Size)
				break;

			Block->Size = (usize) Data.Data - (usize) Block;
			break;
		}

		case ALLOC_OWNS: {
			if (!Data.Data) break;
			usize Start = (usize) Data.Data;
			usize End	= (usize) Data.Data + Data.Size;
			while (Block) {
				usize Base = (usize) Block;
				if (Base <= Start && End <= Base + Block->Size) return Data;
				Block = Block->Prev;
			}
			break;
		}

		case ALLOC_FRAME: {
			if (!Data.Data)
				return (array){0, (void *) ((usize) Block + Block->Size)};

			usize Target = (usize) Data.Data;
			while (Block->Prev) {
				usize Base = (usize) Block;
				if (Base <= Target && Target <= Base + Block->Size) break;
				bump_alloc_block *Prev = Block->Prev;
				Platform_FreeMemory(Block, Block->Capacity);
				BumpAlloc->Last = Block = Prev;
			}
			usize Base = (usize) Block;
			Assert(Base <= Target && Target <= Base + Block->Size);
			Block->Size = Target - Base;
			break;
		}

		case ALLOC_RESET: {
			while (Block->Prev) {
				bump_alloc_block *Prev = Block->Prev;
				Platform_FreeMemory(Block, Block->Capacity);
				Block = Prev;
			}
			Assert((usize) Block == (usize) (BumpAlloc + 1));
			Block->Size		= sizeof(*BumpAlloc) + sizeof(*Block);
			BumpAlloc->Last = Block;
			break;
		}

		case ALLOC_DESTROY: {
			while (Block->Prev) {
				bump_alloc_block *Prev = Block->Prev;
				Platform_FreeMemory(Block, Block->Capacity);
				Block = Prev;
			}
			Assert((usize) Block == (usize) (BumpAlloc + 1));
			Platform_FreeMemory(BumpAlloc, Block->Capacity);
			break;
		}

		default: break;
	}

	return nullarr;
}

allocator
CreateBumpAllocator(usize InitialCapacity, usize DefaultAlign)
{
	if (DefaultAlign) DefaultAlign = AlignPow2(DefaultAlign);
	else DefaultAlign = 2 << SIZE_ALIGN_EXP;

	usize HeaderSize = sizeof(bump_alloc_block) + sizeof(bump_alloc);
	InitialCapacity =
		AlignCapacity(MAX(InitialCapacity, HeaderSize), DefaultAlign);

	bump_alloc_block *Block = Platform_AllocateMemory(InitialCapacity);
	if (Block) {
		bump_alloc *Data = (void *) (Block + 1);
		*Block = (bump_alloc_block){nullptr, HeaderSize, InitialCapacity};
		*Data  = (bump_alloc){Block, DefaultAlign};
	}
	return (allocator){Block, BumpAllocator};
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
	if (!DefaultAlign) DefaultAlign = 2 << SIZE_ALIGN_EXP;
	usize PageSize	= Platform_GetPageSize();
	InitialCapacity = ALIGN_UP(InitialCapacity, PageSize);
	return (allocator){nullptr, BlockAllocator};
}
