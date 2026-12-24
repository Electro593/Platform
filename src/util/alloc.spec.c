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
static thread_local allocator  G_TestAllocator;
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
ResetAlloc()
{
	G_TestAlloc		= (test_alloc){};
	G_TestAllocator = (allocator){&G_TestAlloc, TestAllocProc};
	G_Context		= nullptr;
	PushContext(&G_ContextBase);
	G_ContextBase.Allocator = G_TestAllocator;
}

static void
ResetTempAlloc()
{
	G_TestAlloc		= (test_alloc){};
	G_TestAllocator = (allocator){&G_TestAlloc, TestAllocProc};
	G_Context		= nullptr;
	PushContext(&G_ContextBase);
	G_ContextBase.TempAllocator = G_TestAllocator;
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

TEST(AllocCaps, CallsCaps)
{
	auto Result = AllocCaps(G_TestAllocator);
	Assert(G_TestAlloc.CapsCount-- == 1);
	Assert(G_TestAlloc.Data.Data);
	Assert(G_TestAlloc.Data.Size == sizeof(Result));
	AssertAllocState(G_TestAlloc.Data, 0, 0, nullarr);
	Assert(!MemCmp(&Result, &(alloc_caps){}, sizeof(Result)));
	G_TestAlloc.Caps = true;
	Result			 = AllocCaps(G_TestAllocator);
	Assert(*(u08 *) &Result == 0xFF);
}

TEST(AllocNew, CallsNew)
{
	G_TestAlloc.New = true;
	auto Result		= AllocNew(G_TestAllocator, G_Size, G_Align);
	Assert(G_TestAlloc.NewCount-- == 1);
	AssertAllocState(nullarr, G_Size, G_Align, Result);
	G_TestAlloc.New = false;
}

TEST(AllocResize, CallsResize)
{
	G_TestAlloc.Resize = true;
	auto Result		   = AllocResize(G_TestAllocator, G_Data, G_Size, G_Align);
	Assert(G_TestAlloc.ResizeCount-- == 1);
	AssertAllocState(G_Data, G_Size, G_Align, Result);
}

TEST(AllocResize, HandlesFailedResize)
{
	G_TestAlloc.New = true;
	auto Result		= AllocResize(G_TestAllocator, G_Data, G_Size, G_Align);
	Assert(G_TestAlloc.NewCount-- == 1);
	Assert(G_TestAlloc.FreeCount-- == 1);
	AssertAllocState(G_Data, G_Size, G_Align, Result);
}

TEST(AllocFree, CallsFree)
{
	AllocFree(G_TestAllocator, G_Data);
	Assert(G_TestAlloc.FreeCount-- == 1);
	AssertAllocState(G_Data, 0, 0, nullarr);
}

TEST(AllocPush, CallsFrameWithNullarr)
{
	auto Result = AllocPush(G_TestAllocator);
	Assert(G_TestAlloc.PushCount-- == 1);
	AssertAllocState(nullarr, 0, 0, EArray(Result));
}

TEST(AllocPop, CallsFrameWithFrame)
{
	AllocPop(G_TestAllocator, G_Data.Data);
	Assert(G_TestAlloc.PopCount-- == 1);
	AssertAllocState(EArray(G_Data.Data), 0, 0, nullarr);
}

TEST(AllocReset, CallsReset)
{
	AllocReset(G_TestAllocator);
	Assert(G_TestAlloc.ResetCount-- == 1);
	AssertAllocState(nullarr, 0, 0, nullarr);
}

TEST(AllocDestroy, CallsDestroy)
{
	AllocDestroy(G_TestAllocator);
	Assert(G_TestAlloc.DestroyCount-- == 1);
	AssertAllocState(nullarr, 0, 0, nullarr);
}

TEST(AllocOwns, CallsOwns)
{
	auto Result = AllocOwns(G_TestAllocator, G_Data);
	Assert(G_TestAlloc.OwnsCount-- == 1);
	AssertAllocState(G_Data, 0, 0, nullarr);
	Assert(!Result);
	G_TestAlloc.Owns = true;
	Assert(AllocOwns(G_TestAllocator, G_Data));
}

TEST(AllocStats, CallsStats)
{
	auto Result = AllocStats(G_TestAllocator);
	Assert(G_TestAlloc.StatsCount-- == 1);
	Assert(G_TestAlloc.Data.Data);
	Assert(G_TestAlloc.Data.Size == sizeof(Result));
	AssertAllocState(G_TestAlloc.Data, 0, 0, nullarr);
	Assert(!MemCmp(&Result, &(alloc_caps){}, sizeof(Result)));
	G_TestAlloc.Stats = true;
	Result			  = AllocStats(G_TestAllocator);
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
