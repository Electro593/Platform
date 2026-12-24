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
#include <util/intrin.h>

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

TEST(CopyArray, CopiesSrcIntoDestAndReturnsDest)
{
	u08 Bytes[8] = {};
	MemSet(Bytes + 4, 0xC3, 4);
	array A		 = {4, Bytes};
	array B		 = {4, Bytes + 4};
	array Result = CopyArray(A, B);
	Assert(Result.Size == A.Size);
	Assert(Result.Data == A.Data);
	for (usize I = 0; I < 8; I++) Assert(Bytes[I] == 0xC3);
}

TEST(CopyArray, HandlesLargerSrc)
{
	u08 Bytes[8] = {};
	MemSet(Bytes + 4, 0xC3, 4);
	array A = {2, Bytes};
	array B = {4, Bytes + 4};
	CopyArray(A, B);
	for (usize I = 0; I < 2; I++) Assert(Bytes[I] == 0xC3);
	for (usize I = 2; I < 4; I++) Assert(!Bytes[I]);
}

TEST(CopyArray, HandlesLargerDest)
{
	u08 Bytes[8] = {};
	MemSet(Bytes + 4, 0xC3, 4);
	array A = {4, Bytes};
	array B = {2, Bytes + 4};
	CopyArray(A, B);
	for (usize I = 0; I < 2; I++) Assert(Bytes[I] == 0xC3);
	for (usize I = 2; I < 4; I++) Assert(!Bytes[I]);
}
