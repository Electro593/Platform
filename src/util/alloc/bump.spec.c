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
#include <test.h>
#include <util/alloc.h>
#include <util/array.h>
#include <util/basic.h>

static thread_local bump_alloc * nonnull G_BumpAlloc;
static thread_local allocator			 G_Allocator;

#undef BEFORE_EACH
#define BEFORE_EACH BeforeEach
#undef AFTER_EACH
#define AFTER_EACH AfterEach

static void
BeforeEach()
{
	G_Allocator = CreateBumpAllocator(GetPageSize(), 0);
	G_BumpAlloc = AssertNonnull(G_Allocator.Data);
}

static void
AfterEach()
{ AllocDestroy(G_Allocator); }

TEST(BumpAllocProc, TracksReservedAcrossBlocks)
{
	bool HasStats = AllocCaps(G_Allocator).SupportedOps & ALLOC_STATS;
	Assert(!HasStats || AllocStats(G_Allocator).Reserved == GetPageSize());
	auto Frame = AllocPush(G_Allocator);
	Assert(!HasStats || AllocStats(G_Allocator).Reserved == GetPageSize());
	auto Arr = AllocNew(G_Allocator, 1, GetPageSize());
	Assert(G_BumpAlloc->Last->Prev == &G_BumpAlloc->FirstBlock);
	Arr = AllocResize(G_Allocator, Arr, 2, GetPageSize());
	Assert(G_BumpAlloc->Last->Prev == &G_BumpAlloc->FirstBlock);
	AllocFree(G_Allocator, Arr);
	Assert(G_BumpAlloc->Last->Prev == &G_BumpAlloc->FirstBlock);
	Assert(!HasStats || AllocStats(G_Allocator).Reserved == 2 * GetPageSize());
	AllocPop(G_Allocator, Frame);
	Assert(!HasStats || AllocStats(G_Allocator).Reserved == GetPageSize());
}

TEST(BumpAllocProc, TracksUsedAcrossBlocks)
{
	bool HasStats = AllocCaps(G_Allocator).SupportedOps & ALLOC_STATS;
	Assert(!HasStats || !AllocStats(G_Allocator).Used);
	auto Frame = AllocPush(G_Allocator);
	Assert(
		!HasStats || AllocStats(G_Allocator).Used == sizeof(bump_alloc_frame)
	);
	auto Arr = AllocNew(G_Allocator, 1, GetPageSize());
	Assert(
		!HasStats
		|| AllocStats(G_Allocator).Used == sizeof(bump_alloc_frame) + 1
	);
	Arr = AllocResize(G_Allocator, Arr, 2, GetPageSize());
	Assert(
		!HasStats
		|| AllocStats(G_Allocator).Used == sizeof(bump_alloc_frame) + 2
	);
	AllocFree(G_Allocator, Arr);
	Assert(
		!HasStats || AllocStats(G_Allocator).Used == sizeof(bump_alloc_frame)
	);
	AllocPop(G_Allocator, Frame);
	Assert(!HasStats || !AllocStats(G_Allocator).Used);
}

TEST(BumpAllocProc, TracksFreeAcrossBlocks)
{
	bool HasStats = AllocCaps(G_Allocator).SupportedOps & ALLOC_STATS;
	Assert(
		!HasStats
		|| AllocStats(G_Allocator).Free == GetPageSize() - sizeof(bump_alloc)
	);
	auto Frame = AllocPush(G_Allocator);
	Assert(
		!HasStats
		|| AllocStats(G_Allocator).Free
			   == GetPageSize() - sizeof(bump_alloc) - sizeof(bump_alloc_frame)
	);
	auto Arr1 = AllocNew(G_Allocator, 1, 1);
	Assert(
		!HasStats
		|| AllocStats(G_Allocator).Free
			   == GetPageSize()
					  - sizeof(bump_alloc)
					  - sizeof(bump_alloc_frame)
					  - 1
	);
	auto Arr2 = AllocNew(G_Allocator, 1, GetPageSize());
	Assert(
		!HasStats
		|| AllocStats(G_Allocator).Free
			   == GetPageSize() - sizeof(bump_alloc_block) - 1
	);
	Arr2 = AllocResize(G_Allocator, Arr2, 2, GetPageSize());
	Assert(
		!HasStats
		|| AllocStats(G_Allocator).Free
			   == GetPageSize() - sizeof(bump_alloc_block) - 2
	);
	Arr1 = AllocResize(G_Allocator, Arr1, 2, 1);
	Assert(
		!HasStats
		|| AllocStats(G_Allocator).Free
			   == GetPageSize() - sizeof(bump_alloc_block) - 4
	);
	AllocFree(G_Allocator, Arr2);
	Assert(
		!HasStats
		|| AllocStats(G_Allocator).Free
			   == GetPageSize() - sizeof(bump_alloc_block) - 4
	);
	AllocFree(G_Allocator, Arr1);
	Assert(
		!HasStats
		|| AllocStats(G_Allocator).Free
			   == GetPageSize() - sizeof(bump_alloc_block) - 2
	);
	AllocPop(G_Allocator, Frame);
	Assert(
		!HasStats
		|| AllocStats(G_Allocator).Free == GetPageSize() - sizeof(bump_alloc)
	);
}

TEST(BumpAllocProc, HandlesPushIntoNewBlock)
{
	bool HasStats = AllocCaps(G_Allocator).SupportedOps & ALLOC_STATS;
	auto Arr	  = AllocNew(
		G_Allocator,
		GetPageSize() - sizeof(bump_alloc) - sizeof(bump_alloc_frame) + 1,
		1
	);
	auto Stats = AllocStats(G_Allocator);
	Assert(
		!HasStats
		|| Stats.Used
			   == GetPageSize()
					  - sizeof(bump_alloc)
					  - sizeof(bump_alloc_frame)
					  + 1
	);
	Assert(!HasStats || Stats.Free == sizeof(bump_alloc_frame) - 1);

	auto Frame = AllocPush(G_Allocator);
	Stats	   = AllocStats(G_Allocator);
	Assert(!HasStats || Stats.Used == GetPageSize() - sizeof(bump_alloc) + 1);
	Assert(
		!HasStats
		|| Stats.Free
			   == GetPageSize()
					  - sizeof(bump_alloc_block)
					  - sizeof(bump_alloc_frame)
	);
	Assert(G_BumpAlloc->Last->Prev == &G_BumpAlloc->FirstBlock);
	Assert(ArrayContains(
		LArray(G_BumpAlloc->Last->Size, G_BumpAlloc->Last->Data),
		LArray(sizeof(bump_alloc_frame), Frame)
	));

	AllocFree(G_Allocator, Arr);
	Stats = AllocStats(G_Allocator);
	Assert(!HasStats || Stats.Used == sizeof(bump_alloc_frame));
	Assert(
		!HasStats
		|| Stats.Free
			   == GetPageSize()
					  - sizeof(bump_alloc_block)
					  - sizeof(bump_alloc_frame)
	);

	AllocPop(G_Allocator, Frame);
	Stats = AllocStats(G_Allocator);
	Assert(!HasStats || !Stats.Used);
	Assert(!HasStats || Stats.Free == GetPageSize() - sizeof(bump_alloc_block));
}

TEST(BumpAllocProc, HandlesEmptyAllocOnFullBlock)
{
	auto Arr1 = AllocNew(G_Allocator, G_BumpAlloc->Last->Capacity, 1);
	auto Arr2 = AllocNew(G_Allocator, 0, 1);
	Assert(!G_BumpAlloc->Last->Prev);
	AllocFree(G_Allocator, Arr2);
	AllocFree(G_Allocator, Arr1);
	Assert(!G_BumpAlloc->Last->Size);
}

TEST(BumpAllocProc, HandlesPushAfterEmptyAlloc)
{
	bool HasStats = AllocCaps(G_Allocator).SupportedOps & ALLOC_STATS;
	auto Arr	  = AllocNew(G_Allocator, 0, 1);
	auto Frame	  = AllocPush(G_Allocator);
	Assert(!HasStats || AllocStats(G_Allocator).CurrentAllocations == 2);
	AllocFree(G_Allocator, Arr);
	Assert(!HasStats || AllocStats(G_Allocator).CurrentAllocations == 1);
	AllocPop(G_Allocator, Frame);
	auto Stats = AllocStats(G_Allocator);
	Assert(!HasStats || !Stats.Used);
	Assert(!HasStats || !Stats.CurrentAllocations);
	Assert(!HasStats || Stats.TotalAllocations == 2);
	Assert(!HasStats || !Stats.CurrentFrames);
	Assert(!HasStats || Stats.TotalFrames == 1);
}
