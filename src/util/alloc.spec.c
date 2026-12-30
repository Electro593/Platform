/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <os.h>
#include <shared.h>
#include <test.h>
#include <util/alloc.h>
#include <util/array.h>
#include <util/basic.h>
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
array G_Data  = LArray(0x2345, (void *) 0x5678);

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
			return nullarr;
		case ALLOC_NEW:
			if (!TestAlloc->New) return nullarr;
			TestAlloc->NewCount++;
			break;
		case ALLOC_RESIZE:
			if (!TestAlloc->Resize) return nullarr;
			TestAlloc->ResizeCount++;
			break;
		case ALLOC_FREE	  : TestAlloc->FreeCount++; return nullarr;
		case ALLOC_PUSH	  : TestAlloc->PushCount++; break;
		case ALLOC_POP	  : TestAlloc->PopCount++; return nullarr;
		case ALLOC_RESET  : TestAlloc->ResetCount++; return nullarr;
		case ALLOC_DESTROY: TestAlloc->DestroyCount++; return nullarr;
		case ALLOC_OWNS:
			TestAlloc->OwnsCount++;
			if (TestAlloc->Owns) break;
			return nullarr;
		case ALLOC_STATS:
			TestAlloc->StatsCount++;
			if (TestAlloc->Stats) MemSet(AssertNonnull(Data.Data), -1, 1);
			return nullarr;
		default: Assert(false); return nullarr;
	}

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

TEST(AllocProc, HandlesNull)
{
	allocator Allocator = {};

	auto Caps = AllocCaps(Allocator);
	Assert(!Caps.Multithreaded);
	Assert(!Caps.Resizeable);
	Assert(!Caps.SupportedOps);
	Assert(!Caps.DefaultAlign);

	auto Stats = AllocStats(Allocator);
	Assert(!MemCmpT(&Stats, &(alloc_stats){}));

	array Arr = AllocNew(Allocator, 64, 0);
	Assert(!Arr.Data);
	Assert(!Arr.Size);

	Arr = AllocResize(Allocator, Arr, 128, 0);
	Assert(!Arr.Data);
	Assert(!Arr.Size);

	Assert(!AllocOwns(Allocator, Arr));

	AllocFree(Allocator, Arr);

	auto Frame = AllocPush(Allocator);
	Assert(!Frame);

	AllocPop(Allocator, Frame);

	AllocReset(Allocator);

	AllocDestroy(Allocator);
}

#undef AFTER_EACH
#define AFTER_EACH ResetAlloc

static void
ResetAlloc()
{ PopContext(&G_ContextBase); }

#undef BEFORE_EACH
#define BEFORE_EACH InitAlloc

static void
InitAlloc()
{
	PushContext(&G_ContextBase);
	G_TestAlloc				= (test_alloc){};
	G_Allocator				= (allocator){&G_TestAlloc, TestAllocProc};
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
}

TEST(AllocNew, ReturnsNullarrWhenSizeIsZero)
{
	G_TestAlloc.New = true;
	auto Result		= AllocNew(G_Allocator, 0, G_Align);
	Assert(!Result.Data);
	Assert(!Result.Size);
	AssertAllocState(nullarr, 0, 0, nullarr);
}

TEST(AllocResize, CallsResize)
{
	G_TestAlloc.Resize = true;
	G_TestAlloc.Owns   = true;
	auto Result		   = AllocResize(G_Allocator, G_Data, G_Size, G_Align);
#ifdef _DEBUG
	Assert(G_TestAlloc.OwnsCount-- == 1);
#endif
	Assert(G_TestAlloc.ResizeCount-- == 1);
	AssertAllocState(G_Data, G_Size, G_Align, Result);
}

TEST(AllocResize, FreesAndReturnsNullarrWhenSizeIsZero)
{
	G_TestAlloc.Resize = true;
	G_TestAlloc.Owns   = true;
	auto Result		   = AllocResize(G_Allocator, G_Data, 0, G_Align);
#ifdef _DEBUG
	Assert((G_TestAlloc.OwnsCount -= 2) == 0);
	Assert(G_TestAlloc.FreeCount-- == 1);
#endif
	Assert(!Result.Data);
	Assert(!Result.Size);
	AssertAllocState(G_Data, 0, 0, G_TestAlloc.Result);
}

TEST(AllocResize, HandlesNoResize)
{
	G_TestAlloc.New	 = true;
	G_TestAlloc.Owns = true;
	auto Result		 = AllocResize(G_Allocator, G_Data, G_Size, G_Align);
#ifdef _DEBUG
	Assert((G_TestAlloc.OwnsCount -= 2) == 0);
#endif
	Assert(G_TestAlloc.NewCount-- == 1);
	Assert(G_TestAlloc.FreeCount-- == 1);
	AssertAllocState(G_Data, G_Size, G_Align, Result);
}

TEST(AllocResize, DoesNotFreeAndReturnsNullarrIfResizeFailed)
{
	G_TestAlloc.Owns = true;
	auto Result		 = AllocResize(G_Allocator, G_Data, G_Size, G_Align);
#ifdef _DEBUG
	Assert(G_TestAlloc.OwnsCount-- == 1);
#endif
	Assert(!Result.Data);
	Assert(!Result.Size);
	AssertAllocState(G_Data, G_Size, G_Align, G_TestAlloc.Result);
}

TEST(AllocFree, CallsFree)
{
	G_TestAlloc.Owns = true;
	AllocFree(G_Allocator, G_Data);
#ifdef _DEBUG
	Assert(G_TestAlloc.OwnsCount-- == 1);
	array Result = EArray(&G_TestAlloc);
#else
	array Result = nullarr;
#endif
	Assert(G_TestAlloc.FreeCount-- == 1);
	AssertAllocState(G_Data, 0, 0, Result);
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
	Assert(!MemCmpT(&Result, &(alloc_stats){}));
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
	G_TestAlloc.Owns   = true;
	auto Data		   = G_Data;
	auto Result		   = Realloc(&Data, G_Size);
	Assert(G_TestAlloc.ResizeCount--);
#ifdef _DEBUG
	Assert(G_TestAlloc.OwnsCount--);
#endif
	AssertAllocState(G_Data, G_Size, 0, Data);
	Assert(Result);
	G_TestAlloc.Resize = false;
	Assert(!Realloc(&Data, G_Size));
}

TEST(ReallocAligned, CallsAllocResizeWithAlign)
{
	G_TestAlloc.Resize = true;
	G_TestAlloc.Owns   = true;
	auto Data		   = G_Data;
	auto Result		   = ReallocAligned(&Data, G_Size, G_Align);
	Assert(G_TestAlloc.ResizeCount-- == 1);
#ifdef _DEBUG
	Assert(G_TestAlloc.OwnsCount-- == 1);
#endif
	Assert(Result);
	AssertAllocState(G_Data, G_Size, G_Align, Data);
}

TEST(ReallocAligned, ReturnsFalseOnFailure)
{
	G_TestAlloc.Owns = true;
	auto Data		 = G_Data;
	auto Result		 = ReallocAligned(&Data, G_Size, G_Align);
#ifdef _DEBUG
	Assert(G_TestAlloc.OwnsCount-- == 1);
#endif
	Assert(!Result);
	Assert(Data.Data == G_Data.Data);
	Assert(Data.Size == G_Data.Size);
	AssertAllocState(G_Data, G_Size, G_Align, G_TestAlloc.Result);
}

TEST(Free, CallsAllocFree)
{
	G_TestAlloc.Owns = true;
	auto Data		 = G_Data;
	Free(&Data);
	Assert(G_TestAlloc.FreeCount--);
#ifdef _DEBUG
	Assert(G_TestAlloc.OwnsCount--);
	array Result = EArray(&G_TestAlloc);
#else
	array Result = nullarr;
#endif
	AssertAllocState(G_Data, 0, 0, Result);
	Assert(!Data.Data);
	Assert(!Data.Size);
}

TEST(FreeT, FreesObject)
{
	G_TestAlloc.Owns  = true;
	test_alloc Object = {};
	FreeT(&Object);
	Assert(G_TestAlloc.FreeCount--);
#ifdef _DEBUG
	Assert(G_TestAlloc.OwnsCount--);
	array Result = EArray(&G_TestAlloc);
#else
	array Result = nullarr;
#endif
	AssertAllocState(ArrayT(&Object), 0, 0, Result);
}

#undef BEFORE_EACH
#define BEFORE_EACH InitTempAlloc

static void
InitTempAlloc()
{
	PushContext(&G_ContextBase);
	G_TestAlloc					= (test_alloc){};
	G_Allocator					= (allocator){&G_TestAlloc, TestAllocProc};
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

TEST(TEMP_FRAME, HandlesBreak)
{
	TEMP_FRAME () {
		Assert(G_TestAlloc.PushCount--);
		TEMP_FRAME () {
			Assert(G_TestAlloc.PushCount--);
			break;
			Assert(false);
		}
		Assert(G_TestAlloc.PopCount--);
	}
	Assert(G_TestAlloc.PopCount--);
}

TEST(TEMP_FRAME, HandlesContinue)
{
	TEMP_FRAME () {
		Assert(G_TestAlloc.PushCount--);
		TEMP_FRAME () {
			Assert(G_TestAlloc.PushCount--);
			continue;
			Assert(false);
		}
		Assert(G_TestAlloc.PopCount--);
	}
	Assert(G_TestAlloc.PopCount--);
}

TEST(TEMP_FRAME, HandlesGoto)
{
	TEMP_FRAME () {
		Assert(G_TestAlloc.PushCount--);
		TEMP_FRAME () {
			Assert(G_TestAlloc.PushCount--);
			goto exit;
			Assert(false);
		}
		Assert(false);
	}
exit:
	Assert((G_TestAlloc.PopCount -= 2) == 0);
}

static void
TempFrameEarlyReturn()
{
	TEMP_FRAME () {
		Assert(G_TestAlloc.PushCount--);
		TEMP_FRAME () {
			Assert(G_TestAlloc.PushCount--);
			return;
			Assert(false);
		}
		Assert(false);
	}
	Assert(false);
}

TEST(TEMP_FRAME, HandlesReturn)
{
	TempFrameEarlyReturn();
	Assert((G_TestAlloc.PopCount -= 2) == 0);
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
#define AFTER_EACH DestroyAlloc

typedef struct alloc_entry {
	struct alloc_entry *Prev;
	struct alloc_entry *Frame;
	array				Data;
} alloc_entry;

typedef struct alloc_case {
	allocator (*Ctor)(usize, usize);
} alloc_case;

#define ALLOC_CASES {CreateBumpAllocator}

static void
DestroyAlloc()
{
	if (!G_Allocator.Data) return;
	AllocDestroy(G_Allocator);
	G_Allocator.Data = nullptr;
}

DTEST(Allocator, HasBaselineCaps, alloc_case, ALLOC_CASES)
{
	usize InitialCapacity = 1 * 1024 * 1024;
	G_Allocator			  = Data->Ctor(InitialCapacity, G_Align);
	auto Caps			  = AllocCaps(G_Allocator);
	Assert(Caps.SupportedOps & ALLOC_CAPS);
	Assert(Caps.SupportedOps & ALLOC_NEW);
	Assert(
		!(Caps.SupportedOps & ALLOC_FRAME) || (Caps.SupportedOps & ALLOC_FREE)
	);
	Assert(Caps.Name.Text);
	Assert(Caps.Name.Length);
}

DTEST(Allocator, StressTest, alloc_case, ALLOC_CASES)
{
	usize InitialCapacity = 1 * 1024 * 1024;
	G_Allocator			  = Data->Ctor(InitialCapacity, G_Align);

	auto Caps = AllocCaps(G_Allocator);

	bool HasFree  = Caps.SupportedOps & ALLOC_FREE;
	bool HasReset = Caps.SupportedOps & ALLOC_RESET;
	bool HasFrame = Caps.SupportedOps & ALLOC_FRAME;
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

	usize InvFrameWeight, MaxSize, MaxAlign, OpSides;
	usize RandOp, RandSize, RandAlign;

	InvFrameWeight = 8;
	MaxSize		   = GetPageSize() * 4;
	MaxAlign	   = Log2(MaxSize);

	OpSides = InvFrameWeight * 3 + 1;
	if (!HasFrame) OpSides--;
	if (!HasFree) OpSides -= InvFrameWeight;

	alloc_entry Entries[0x3FFF];
	for (usize I = 0; I < 4; I++) {
		usize E = 0;
		InitT(Entries[E++]);

		alloc_entry * nonnull			 LastFrame = &Entries[0];
		alloc_entry * nonnull			 RandFrame;
		alloc_entry * nonnull * nullable RandNew;

		for (; E < ARRAY_COUNT(Entries); E++) {
			if (HasStats) {
				Stats = AllocStats(G_Allocator);
				Assert(Stats.Used + Stats.Free <= Stats.Reserved);
				Assert(Stats.CurrentAllocations <= Stats.TotalAllocations);
				Assert(Stats.CurrentFrames <= Stats.TotalFrames);
			}

			RandOp = S32_RandRange(&Rand, 0, OpSides) / InvFrameWeight;
			if (RandOp == 3) RandOp += S32_RandRange(&Rand, 0, 2);

			if (RandOp == 1 || RandOp == 2 || RandOp == 4) {
				RandFrame = LastFrame;
				while (RandFrame->Frame && S32_RandRange(&Rand, 0, 2))
					RandFrame = RandFrame->Frame;
			}

			if (RandOp == 4 && !RandFrame->Frame) RandOp = 3;

			if (RandOp == 1 || RandOp == 2) {
				RandNew = &RandFrame->Prev;
				if (*RandNew)
					while ((*RandNew)->Prev && S32_RandRange(&Rand, 0, 2))
						RandNew = &(*RandNew)->Prev;
				else RandOp = 0;
			}

			if (RandOp == 0 || RandOp == 1) {
				RandSize  = S32_RandRange(&Rand, 1, MaxSize + 1);
				RandAlign = 1 << S32_RandRange(&Rand, 0, MaxAlign);
			}

			switch (RandOp) {
				case 0: {
					auto New = AllocNew(G_Allocator, RandSize, RandAlign);
					Assert(New.Data);
					Assert(!((usize) New.Data & (RandAlign - 1)));
					Assert(New.Size == RandSize);
					Entries[E] = (alloc_entry){LastFrame->Prev, LastFrame, New};
					LastFrame->Prev = &Entries[E];
					if (HasOwns) Assert(AllocOwns(G_Allocator, New));
					if (HasStats) {
						alloc_stats S = AllocStats(G_Allocator);
						Assert(Stats.CurrentFrames == S.CurrentFrames);
						Assert(Stats.TotalFrames == S.TotalFrames);
						Assert(
							Stats.CurrentAllocations + 1 == S.CurrentAllocations
						);
						Assert(
							Stats.TotalAllocations + 1 == S.TotalAllocations
						);
						Assert(
							Stats.Used + LastFrame->Prev->Data.Size == S.Used
						);
					}
				} break;

				case 1: {
					auto  OldData = (*RandNew)->Data;
					ssize Delta	  = RandSize - OldData.Size;
					auto  NewData =
						AllocResize(G_Allocator, OldData, RandSize, RandAlign);
					Assert(NewData.Data);
					Assert(!((usize) NewData.Data & (RandAlign - 1)));
					Assert(NewData.Size == RandSize);
					if (ArrayOwns(OldData, NewData.Data)) {
						(*RandNew)->Data = NewData;
					} else {
						(*RandNew) = (*RandNew)->Prev;
						Entries[E] =
							(alloc_entry){LastFrame->Prev, LastFrame, NewData};
						LastFrame->Prev = &Entries[E];
					}
					if (HasOwns) Assert(AllocOwns(G_Allocator, NewData));
					if (HasStats) {
						alloc_stats S = AllocStats(G_Allocator);
						Assert(Stats.CurrentFrames == S.CurrentFrames);
						Assert(Stats.TotalFrames == S.TotalFrames);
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
					auto OldData = (*RandNew)->Data;
					AllocFree(G_Allocator, (*RandNew)->Data);
					if (HasStats) {
						alloc_stats S = AllocStats(G_Allocator);
						Assert(Stats.CurrentFrames == S.CurrentFrames);
						Assert(Stats.TotalFrames == S.TotalFrames);
						Assert(
							Stats.CurrentAllocations - 1 == S.CurrentAllocations
						);
						Assert(Stats.TotalAllocations == S.TotalAllocations);
						Assert(Stats.Used - OldData.Size == S.Used);
					}
					*RandNew = (*RandNew)->Prev;
				} break;

				case 3: {
					auto Frame = AllocPush(G_Allocator);
					Assert(Frame);
					Entries[E] = (alloc_entry){
						nullptr,
						LastFrame,
						LArray(HasStats ? Stats.Used : 0, Frame)
					};
					LastFrame = &Entries[E];
					if (HasStats) {
						alloc_stats S = AllocStats(G_Allocator);
						Assert(Stats.CurrentFrames + 1 == S.CurrentFrames);
						Assert(Stats.TotalFrames + 1 == S.TotalFrames);
						if (Stats.CurrentAllocations == S.CurrentAllocations) {
							Assert(
								Stats.TotalAllocations == S.TotalAllocations
							);
						} else {
							Assert(
								Stats.CurrentAllocations + 1
								== S.CurrentAllocations
							);
							Assert(
								Stats.TotalAllocations + 1 == S.TotalAllocations
							);
						}
						Assert(Stats.Used <= S.Used);
					}
				} break;

				case 4: {
					AllocPop(G_Allocator, RandFrame->Data.Data);
					if (HasStats) {
						usize		 PoppedCount = 1;
						usize		 PrevUsed	 = RandFrame->Data.Size;
						alloc_entry *PrevFrame	 = LastFrame;
						while (PrevFrame != RandFrame) {
							Assert(PrevFrame);
							PrevFrame = PrevFrame->Frame;
							PoppedCount++;
						}

						alloc_stats S = AllocStats(G_Allocator);
						Assert(
							Stats.CurrentFrames - PoppedCount == S.CurrentFrames
						);
						Assert(Stats.TotalFrames == S.TotalFrames);
						Assert(
							Stats.CurrentAllocations >= S.CurrentAllocations
						);
						Assert(Stats.TotalAllocations == S.TotalAllocations);
						Assert(PrevUsed >= S.Used);
					}
					LastFrame = RandFrame->Frame;
				} break;
			}

			PrevStats = Stats;
		}

		if (!HasReset) break;
		if (HasStats) Stats = AllocStats(G_Allocator);
		AllocReset(G_Allocator);
		if (HasStats) {
			auto S = AllocStats(G_Allocator);
			Assert(S.Reserved >= InitialStats.Reserved);
			Assert(S.Free >= InitialStats.Free);
			Assert(!S.Used);
			Assert(!S.CurrentAllocations);
			Assert(S.TotalAllocations == Stats.TotalAllocations);
			Assert(!S.CurrentFrames);
			Assert(S.TotalFrames == Stats.TotalFrames);
		}
	}
}
