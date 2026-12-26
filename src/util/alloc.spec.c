/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "context.h"

#include <os.h>
#include <shared.h>
#include <test.h>
#include <util/alloc.h>
#include <util/array.h>
#include <util/context.h>
#include <util/intrin.h>
#include <util/scalar.h>

typedef struct test_alloc {
	bool Caps;
	bool New;
	bool Resize;
	bool Owns;
	bool Stats;

	array Data;
	usize Size;
	usize Align;
	array Result;

	usize CapsCount;
	usize NewCount;
	usize ResizeCount;
	usize FreeCount;
	usize PushCount;
	usize PopCount;
	usize ResetCount;
	usize DestroyCount;
	usize OwnsCount;
	usize StatsCount;
} test_alloc;

static thread_local test_alloc G_TestAlloc;
static thread_local allocator  G_Allocator;
static thread_local context	   G_ContextBase;

usize G_Size  = 0x1234;
usize G_Align = 64;
array G_Data  = (array){0x2345, (void *) 0x5678};

static array
TestAllocProc(
	void * nullable AllocData,
	alloc_op		Op,
	array			Data,
	usize			Size,
	usize			Align
)
{
	test_alloc *TestAlloc = AllocData;

	if (Data.Data) TestAlloc->Data = Data;
	if (Size) TestAlloc->Size = Size;
	if (Align) TestAlloc->Align = Align;

	switch (Op) {
		case ALLOC_CAPS:
			TestAlloc->CapsCount++;
			if (TestAlloc->Caps) MemSet(AssertNonnull(Data.Data), -1, 1);
			break;
		case ALLOC_NEW:
			TestAlloc->NewCount++;
			if (!TestAlloc->New) break;
			goto some;
		case ALLOC_RESIZE:
			if (!TestAlloc->Resize) break;
			TestAlloc->ResizeCount++;
			goto some;
		case ALLOC_FREE: TestAlloc->FreeCount++; break;
		case ALLOC_FRAME:
			if (Data.Data) {
				TestAlloc->PopCount++;
				break;
			}
			TestAlloc->PushCount++;

			goto some;
		case ALLOC_RESET  : TestAlloc->ResetCount++; break;
		case ALLOC_DESTROY: TestAlloc->DestroyCount++; break;
		case ALLOC_OWNS:
			TestAlloc->OwnsCount++;
			if (!TestAlloc->Owns) break;
			goto some;
		case ALLOC_STATS:
			TestAlloc->StatsCount++;
			if (TestAlloc->Stats) MemSet(AssertNonnull(Data.Data), -1, 1);
			break;
		default: Assert(false);
	}

	return nullarr;

some:
	TestAlloc->Result = EArray(&G_TestAlloc);
	return TestAlloc->Result;
}

static void
AssertAllocState(array Data, usize Size, usize Align, array Result)
{
	Assert(!G_TestAlloc.CapsCount);
	Assert(!G_TestAlloc.NewCount);
	Assert(!G_TestAlloc.ResizeCount);
	Assert(!G_TestAlloc.FreeCount);
	Assert(!G_TestAlloc.PushCount);
	Assert(!G_TestAlloc.PopCount);
	Assert(!G_TestAlloc.ResetCount);
	Assert(!G_TestAlloc.DestroyCount);
	Assert(!G_TestAlloc.OwnsCount);
	Assert(!G_TestAlloc.StatsCount);
	Assert(G_TestAlloc.Data.Data == Data.Data);
	Assert(G_TestAlloc.Data.Size == Data.Size);
	Assert(G_TestAlloc.Size == Size);
	Assert(G_TestAlloc.Align == Align);
	Assert(G_TestAlloc.Result.Data == Result.Data);
	Assert(G_TestAlloc.Result.Size == Result.Size);
}

#undef BEFORE_EACH
#define BEFORE_EACH ResetAlloc

static void
ResetAlloc()
{
	G_TestAlloc = (test_alloc){};
	G_Allocator = (allocator){&G_TestAlloc, TestAllocProc};
	G_Context	= nullptr;
	PushContext(&G_ContextBase);
	G_ContextBase.Allocator = G_Allocator;
}

TEST(AllocCaps, CallsCaps)
{
	auto Result = AllocCaps(G_Allocator);
	Assert(G_TestAlloc.CapsCount-- == 1);
	Assert(G_TestAlloc.Data.Data);
	Assert(G_TestAlloc.Data.Size == sizeof(Result));
	AssertAllocState(G_TestAlloc.Data, 0, 0, nullarr);
	Assert(!MemCmp(&Result, &(alloc_caps){}, sizeof(Result)));
	G_TestAlloc.Caps = true;
	Result			 = AllocCaps(G_Allocator);
	Assert(*(u08 *) &Result == 0xFF);
}

TEST(AllocNew, CallsNew)
{
	G_TestAlloc.New = true;
	auto Result		= AllocNew(G_Allocator, G_Size, G_Align);
	Assert(G_TestAlloc.NewCount-- == 1);
	AssertAllocState(nullarr, G_Size, G_Align, Result);
	G_TestAlloc.New = false;
}

TEST(AllocResize, CallsResize)
{
	G_TestAlloc.Resize = true;
	auto Result		   = AllocResize(G_Allocator, G_Data, G_Size, G_Align);
	Assert(G_TestAlloc.ResizeCount-- == 1);
	AssertAllocState(G_Data, G_Size, G_Align, Result);
}

TEST(AllocResize, HandlesFailedResize)
{
	G_TestAlloc.New = true;
	auto Result		= AllocResize(G_Allocator, G_Data, G_Size, G_Align);
	Assert(G_TestAlloc.NewCount-- == 1);
	Assert(G_TestAlloc.FreeCount-- == 1);
	AssertAllocState(G_Data, G_Size, G_Align, Result);
}

TEST(AllocFree, CallsFree)
{
	AllocFree(G_Allocator, G_Data);
	Assert(G_TestAlloc.FreeCount-- == 1);
	AssertAllocState(G_Data, 0, 0, nullarr);
}

TEST(AllocPush, CallsFrameWithNullarr)
{
	auto Result = AllocPush(G_Allocator);
	Assert(G_TestAlloc.PushCount-- == 1);
	AssertAllocState(nullarr, 0, 0, EArray(Result));
}

TEST(AllocPop, CallsFrameWithFrame)
{
	AllocPop(G_Allocator, G_Data.Data);
	Assert(G_TestAlloc.PopCount-- == 1);
	AssertAllocState(EArray(G_Data.Data), 0, 0, nullarr);
}

TEST(AllocReset, CallsReset)
{
	AllocReset(G_Allocator);
	Assert(G_TestAlloc.ResetCount-- == 1);
	AssertAllocState(nullarr, 0, 0, nullarr);
}

TEST(AllocDestroy, CallsDestroy)
{
	AllocDestroy(G_Allocator);
	Assert(G_TestAlloc.DestroyCount-- == 1);
	AssertAllocState(nullarr, 0, 0, nullarr);
}

TEST(AllocOwns, CallsOwns)
{
	auto Result = AllocOwns(G_Allocator, G_Data);
	Assert(G_TestAlloc.OwnsCount-- == 1);
	AssertAllocState(G_Data, 0, 0, nullarr);
	Assert(!Result);
	G_TestAlloc.Owns = true;
	Assert(AllocOwns(G_Allocator, G_Data));
}

TEST(AllocStats, CallsStats)
{
	auto Result = AllocStats(G_Allocator);
	Assert(G_TestAlloc.StatsCount-- == 1);
	Assert(G_TestAlloc.Data.Data);
	Assert(G_TestAlloc.Data.Size == sizeof(Result));
	AssertAllocState(G_TestAlloc.Data, 0, 0, nullarr);
	Assert(!MemCmp(&Result, &(alloc_caps){}, sizeof(Result)));
	G_TestAlloc.Stats = true;
	Result			  = AllocStats(G_Allocator);
	Assert(*(u08 *) &Result == 0xFF);
}

TEST(Alloc, CallsAllocNew)
{
	G_TestAlloc.New = true;
	auto Result		= Alloc(G_Size);
	Assert(G_TestAlloc.NewCount--);
	AssertAllocState(nullarr, G_Size, 0, Result);
}

TEST(AllocAligned, CallsAllocNewWithAlign)
{
	G_TestAlloc.New = true;
	auto Result		= AllocAligned(G_Size, G_Align);
	Assert(G_TestAlloc.NewCount--);
	AssertAllocState(nullarr, G_Size, G_Align, Result);
}

TEST(AllocT, AllocsAnUninitializedObject)
{
	G_TestAlloc.New	   = true;
	test_alloc *Object = AllocT(Object);
	Assert(G_TestAlloc.NewCount--);
	AssertAllocState(
		nullarr,
		sizeof(*Object),
		alignof(typeof(*Object)),
		EArray(Object)
	);
}

TEST(NewT, AllocsAnInitializedObject)
{
	G_TestAlloc.New	   = true;
	test_alloc *Object = NewT(Object, .Caps = true, .Resize = true);
	Assert(Object->Caps);
	Assert(!Object->New);
	Assert(Object->Resize);
}

TEST(Realloc, CallsAllocResize)
{
	G_TestAlloc.Resize = true;
	auto Data		   = G_Data;
	auto Result		   = Realloc(&Data, G_Size);
	Assert(G_TestAlloc.ResizeCount--);
	AssertAllocState(G_Data, G_Size, 0, Data);
	Assert(Result);
	G_TestAlloc.Resize = false;
	Assert(!Realloc(&Data, G_Size));
}

TEST(ReallocAligned, CallsAllocResizeWithAlign)
{
	G_TestAlloc.Resize = true;
	auto Data		   = G_Data;
	auto Result		   = ReallocAligned(&Data, G_Size, G_Align);
	Assert(G_TestAlloc.ResizeCount--);
	AssertAllocState(G_Data, G_Size, G_Align, Data);
	Assert(Result);
	G_TestAlloc.Resize = false;
	Assert(!Realloc(&Data, G_Size));
}

TEST(Free, CallsAllocFree)
{
	auto Data = G_Data;
	Free(&Data);
	Assert(G_TestAlloc.FreeCount--);
	AssertAllocState(G_Data, 0, 0, nullarr);
	Assert(!Data.Data);
	Assert(!Data.Size);
}

TEST(FreeT, FreesObject)
{
	test_alloc Object = {};
	FreeT(&Object);
	Assert(G_TestAlloc.FreeCount--);
	AssertAllocState((array){sizeof(Object), &Object}, 0, 0, nullarr);
}

#undef BEFORE_EACH
#define BEFORE_EACH ResetTempAlloc

static void
ResetTempAlloc()
{
	G_TestAlloc = (test_alloc){};
	G_Allocator = (allocator){&G_TestAlloc, TestAllocProc};
	G_Context	= nullptr;
	PushContext(&G_ContextBase);
	G_ContextBase.TempAllocator = G_Allocator;
}

TEST(AllocTemp, CallsTempNew)
{
	G_TestAlloc.New = true;
	auto Result		= AllocTemp(G_Size);
	Assert(G_TestAlloc.NewCount--);
	AssertAllocState(nullarr, G_Size, 0, Result);
}

TEST(AllocTempAligned, CallsTempNewWithAlign)
{
	G_TestAlloc.New = true;
	auto Result		= AllocTempAligned(G_Size, G_Align);
	Assert(G_TestAlloc.NewCount--);
	AssertAllocState(nullarr, G_Size, G_Align, Result);
}

TEST(PushTemp, CallsTempPush)
{
	auto Result = PushTemp();
	Assert(G_TestAlloc.PushCount--);
	AssertAllocState(nullarr, 0, 0, EArray(Result));
}

TEST(PopTemp, CallsTempPop)
{
	alloc_frame *Frame = (void *) &G_TestAlloc;
	PopTemp(&Frame);
	Assert(G_TestAlloc.PopCount--);
	AssertAllocState(EArray((void *) &G_TestAlloc), 0, 0, nullarr);
	Assert(!Frame);
}

TEST(ResetTemp, CallsTempReset)
{
	ResetTemp();
	Assert(G_TestAlloc.ResetCount--);
	AssertAllocState(nullarr, 0, 0, nullarr);
}

TEST(TEMP_FRAME, PushesAndPopsTemp)
{
	TEMP_FRAME () {
		Assert(G_TestAlloc.PushCount--);
		TEMP_FRAME (Foo) {
			Assert(G_TestAlloc.PushCount--);
			TEMP_FRAME () Assert(G_TestAlloc.PushCount--);
			Assert(G_TestAlloc.PopCount--);
		}
		Assert(G_TestAlloc.PopCount--);
	}
	Assert(G_TestAlloc.PopCount--);
}

TEST(AlignOsAllocSize, NoChangeOnSmallAligned)
{
	usize PageSize = GetPageSize();
	usize Result   = AlignOsAllocSize(4 * PageSize, PageSize);
	Assert(Result == 4 * PageSize);
}

TEST(AlignOsAllocSize, RaisesSmallerAlignToPageSize)
{
	usize PageSize = GetPageSize();
	usize Result   = AlignOsAllocSize(4 * PageSize + 1, PageSize);
	Assert(Result == 5 * PageSize);
}

TEST(AlignOsAllocSize, AddsPagesWhenLargerAlign)
{
	usize PageSize = GetPageSize();
	usize Result   = AlignOsAllocSize(4 * PageSize, PageSize * 4);
	Assert(Result == 7 * PageSize);
}

#undef BEFORE_EACH
#define BEFORE_EACH nullptr
#undef AFTER_EACH
#define AFTER_EACH ResetReal

typedef allocator (*alloc_ctor)(usize, usize);

typedef struct alloc_entry {
	struct alloc_entry *Prev;

	alloc_op Op;
	array	 Data;
} alloc_entry;

static void
ResetReal()
{
	if (!G_Allocator.Data) return;
	AllocDestroy(G_Allocator);
	G_Allocator.Data = nullptr;
}

DTEST(Allocator, StressTest, alloc_ctor, CreateBumpAllocator)
{
	usize InitialCapacity = 64 * 1024 * 1024;
	G_Allocator			  = (*Data)(InitialCapacity, G_Align);

	auto Caps = AllocCaps(G_Allocator);

	bool HasReset = Caps.SupportedOps & ALLOC_RESET;
	bool HasOwns  = Caps.SupportedOps & ALLOC_OWNS;
	bool HasStats = Caps.SupportedOps & ALLOC_STATS;

	if (HasOwns) Assert(!AllocOwns(G_Allocator, nullarr));

	alloc_stats InitialStats, PrevStats, Stats;
	if (HasStats) {
		Stats = PrevStats = InitialStats = AllocStats(G_Allocator);
		Assert(Stats.Reserved >= InitialCapacity);
		Assert(Stats.Free < Stats.Reserved);
		Assert(!Stats.Used);
	}

	random Rand = Rand_Init(0x1234);

	for (usize I = 0; I < 4; I++) {
		alloc_entry	 Entries[0x3FFF];
		alloc_entry *LastNew = nullptr;
		for (usize J = 0, E = 0; J < ARRAY_COUNT(Entries); J++) {
			if (HasStats) {
				Stats = AllocStats(G_Allocator);
				Assert(Stats.Used + Stats.Free <= Stats.Reserved);
				Assert(Stats.CurrentAllocations <= Stats.TotalAllocations);
			}

			while (LastNew && !LastNew->Data.Data) LastNew = LastNew->Prev;

			usize RandOp	= S32_RandRange(&Rand, 0, 3);
			usize RandSize	= S32_RandRange(&Rand, 0, 512);
			usize RandAlign = 1 << S32_RandRange(&Rand, 0, 10);

			alloc_entry *RandNew = LastNew;
			if (RandOp) {
				if (LastNew) {
					alloc_entry *FirstNew = LastNew;
					while (
						RandNew->Prev
						&& (!RandNew->Data.Data || S32_RandRange(&Rand, 0, 2))
					)
					{
						RandNew = RandNew->Prev;
						if (RandNew->Data.Data) FirstNew = RandNew;
					}
					if (!RandNew->Data.Data) RandNew = FirstNew;
				} else {
					RandOp = 0;
				}
			}

			switch (RandOp) {
				case 0: {
					auto New = AllocNew(G_Allocator, RandSize, RandAlign);
					Assert(New.Data);
					Assert(!((usize) New.Data & (RandAlign - 1)));
					Assert(New.Size == RandSize);
					Entries[E++] = (alloc_entry){LastNew, ALLOC_NEW, New};
					LastNew		 = &Entries[E - 1];
					if (HasOwns) Assert(AllocOwns(G_Allocator, New));
					if (HasStats) {
						alloc_stats S = AllocStats(G_Allocator);
						Assert(
							Stats.CurrentAllocations + 1 == S.CurrentAllocations
						);
						Assert(
							Stats.TotalAllocations + 1 == S.TotalAllocations
						);
						Assert(Stats.Used + LastNew->Data.Size == S.Used);
					}
				} break;

				case 1: {
					ssize Delta	  = RandSize - RandNew->Data.Size;
					RandNew->Data = AllocResize(
						G_Allocator,
						RandNew->Data,
						RandSize,
						RandAlign
					);
					Assert(RandNew->Data.Data);
					Assert(!((usize) RandNew->Data.Data & (RandAlign - 1)));
					Assert(RandNew->Data.Size == RandSize);
					if (HasOwns) Assert(AllocOwns(G_Allocator, RandNew->Data));
					if (HasStats) {
						alloc_stats S = AllocStats(G_Allocator);
						Assert(
							Stats.CurrentAllocations == S.CurrentAllocations
						);
						Assert(
							Stats.TotalAllocations == S.TotalAllocations
							|| Stats.TotalAllocations + 1 == S.TotalAllocations
						);
						Assert(Stats.Used + Delta == S.Used);
					}
				} break;

				case 2: {
					AllocFree(G_Allocator, RandNew->Data);
					if (HasStats) {
						alloc_stats S = AllocStats(G_Allocator);
						Assert(
							Stats.CurrentAllocations - 1 == S.CurrentAllocations
						);
						Assert(Stats.TotalAllocations == S.TotalAllocations);
						Assert(Stats.Used - RandNew->Data.Size == S.Used);
					}
					RandNew->Data = nullarr;
				} break;
			}

			PrevStats = Stats;
		}

		if (!HasReset) break;
		if (HasStats) PrevStats = AllocStats(G_Allocator);
		AllocReset(G_Allocator);
		if (HasStats) {
			Stats = AllocStats(G_Allocator);
			Assert(Stats.TotalAllocations == PrevStats.TotalAllocations);
			Assert(!Stats.CurrentAllocations);
			Assert(Stats.Reserved >= InitialStats.Reserved);
			Assert(Stats.Free == InitialStats.Free);
			Assert(!Stats.Used);
		}
	}
}
