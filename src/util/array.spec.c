/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <shared.h>
#include <test.h>
#include <util/array.h>
#include <util/basic.h>
#include <util/intrin.h>

TEST(LArray, CreatesSizedArray)
{
	array Array = LArray(12, (void *) 0x2345);
	Assert(Array.Size == 12);
	Assert((usize) Array.Data == 0x2345);
}

TEST(nullarr, IsNullArray)
{
	array Array = nullarr;
	Assert(!Array.Size);
	Assert(!Array.Data);
}

TEST(EArray, IsEmptyArray)
{
	int	  Data;
	array Array = EArray(&Data);
	Assert(!Array.Size);
	Assert(Array.Data == &Data);
}

TEST(ArrayT, CreatesTypedArray)
{
	int	  Data;
	array Array = ArrayT(&Data);
	Assert(Array.Size == sizeof(Data));
	Assert(Array.Data == &Data);
}

TEST(SliceArray, ReturnsPortionOfArray)
{
	array Array	 = {91, (void *) 0x1234};
	array Sliced = SliceArray(Array, 4, 4);
	Assert((usize) Sliced.Data == (usize) Array.Data + 4);
	Assert(Sliced.Size == 4);
}

TEST(SliceArray, HandlesNullarr)
{
	array Sliced = SliceArray(nullarr, 2, 8);
	Assert(!Sliced.Data);
	Assert(!Sliced.Size);
}

TEST(SliceArray, ClampsSize)
{
	array Array	 = {4, (void *) 0x1234};
	array Sliced = SliceArray(Array, 2, 8);
	Assert((usize) Sliced.Data == (usize) Array.Data + 2);
	Assert(Sliced.Size == 2);
}

TEST(SliceArray, ClampsOffset)
{
	array Array	 = {4, (void *) 0x1234};
	array Sliced = SliceArray(Array, 8, 2);
	Assert((usize) Sliced.Data == (usize) Array.Data + 4);
	Assert(!Sliced.Size);
}

TEST(ArrayFill, FillsTheArrayWithByte)
{
	u08	  Bytes[8] = {1, 2, 3, 4, 5, 6, 7, 8};
	array Arr	   = LArray(ARRAY_COUNT(Bytes), Bytes);
	array Result   = ArrayFill(Arr, 0x8D);
	Assert(Result.Size == Arr.Size);
	Assert(Result.Data == Arr.Data);
	for (usize I = 0; I < 8; I++) Assert(Bytes[I] == 0x8D);
}

TEST(ArrayClear, ClearsTheArrayToZero)
{
	u08	  Bytes[8] = {1, 2, 3, 4, 5, 6, 7, 8};
	array Arr	   = LArray(ARRAY_COUNT(Bytes), Bytes);
	array Result   = ArrayClear(Arr);
	Assert(Result.Size == Arr.Size);
	Assert(Result.Data == Arr.Data);
	for (usize I = 0; I < 8; I++) Assert(!Bytes[I]);
}

TEST(ArrayCopy, CopiesSrcIntoDestAndReturnsDest)
{
	u08 Bytes[8] = {};
	MemSet(Bytes + 4, 0xC3, 4);
	array A		 = {4, Bytes};
	array B		 = {4, Bytes + 4};
	array Result = ArrayCopy(A, B);
	Assert(Result.Size == A.Size);
	Assert(Result.Data == A.Data);
	for (usize I = 0; I < 8; I++) Assert(Bytes[I] == 0xC3);
}

TEST(ArrayCopy, HandlesLargerSrc)
{
	u08 Bytes[8] = {};
	MemSet(Bytes + 4, 0xC3, 4);
	array A = {2, Bytes};
	array B = {4, Bytes + 4};
	ArrayCopy(A, B);
	for (usize I = 0; I < 2; I++) Assert(Bytes[I] == 0xC3);
	for (usize I = 2; I < 4; I++) Assert(!Bytes[I]);
}

TEST(ArrayCopy, HandlesLargerDest)
{
	u08 Bytes[8] = {};
	MemSet(Bytes + 4, 0xC3, 4);
	array A = {4, Bytes};
	array B = {2, Bytes + 4};
	ArrayCopy(A, B);
	for (usize I = 0; I < 2; I++) Assert(Bytes[I] == 0xC3);
	for (usize I = 2; I < 4; I++) Assert(!Bytes[I]);
}

DTEST(
	ArrayOwns,
	Case,
	((struct test_array_owns_case {
		usize Size;
		usize Data;
		usize Target;
		bool  Result;
	}[]){
		{0, 0, 0x1234, false},
		{50, 0x1230, 0x1234, true},
		{0x40, 0x1000, 0x1040, false}
	})
)
{
	Assert(
		ArrayOwns(
			LArray(Data->Size, (void *) Data->Data),
			(void *) Data->Target
		)
		== Data->Result
	);
}

DTEST(
	ArrayContains,
	Case,
	((struct test_array_contains_case {
		usize ParentSize;
		usize ParentData;
		usize ChildSize;
		usize ChildData;
		bool  Result;
	}[]){
		{50, 0x1000, 20, 0x1010, true},
		{0, 0, 0, 0, true},
		{0, 0, 0, 0x1000, false},
		{100, 0x1000, 0, 0, false},
		{0x40, 0x1000, 0, 0x1040, true}
	})
)
{
	Assert(
		ArrayContains(
			LArray(Data->ParentSize, (void *) Data->ParentData),
			LArray(Data->ChildSize, (void *) Data->ChildData)
		)
		== Data->Result
	);
}
