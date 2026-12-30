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
#include <util/basic.h>

TEST(memset, ZeroSizeNop)
{
	char Buf[] = {0, 1, 2, 3, 4, 5, 6, 7};
	memset(&Buf[2], 9, (usize) 0);
	Assert(Buf[0] == 0);
	Assert(Buf[1] == 1);
	Assert(Buf[2] == 2);
	Assert(Buf[3] == 3);
	Assert(Buf[4] == 4);
	Assert(Buf[5] == 5);
	Assert(Buf[6] == 6);
	Assert(Buf[7] == 7);
}

TEST(memset, SetsMemory)
{
	char Buf[] = {0, 1, 2, 3, 4, 5, 6, 7};
	memset(&Buf[2], 9, 4);
	Assert(Buf[0] == 0);
	Assert(Buf[1] == 1);
	Assert(Buf[2] == 9);
	Assert(Buf[3] == 9);
	Assert(Buf[4] == 9);
	Assert(Buf[5] == 9);
	Assert(Buf[6] == 6);
	Assert(Buf[7] == 7);
}

TEST(memcpy, ZeroSizeNop)
{
	char Buf[] = {0, 1, 2, 3, 4, 5, 6, 7};
	memcpy(&Buf[1], &Buf[3], 0);
	Assert(Buf[0] == 0);
	Assert(Buf[1] == 1);
	Assert(Buf[2] == 2);
	Assert(Buf[3] == 3);
	Assert(Buf[4] == 4);
	Assert(Buf[5] == 5);
	Assert(Buf[6] == 6);
	Assert(Buf[7] == 7);
}

TEST(memcpy, IntersectingDestSrc)
{
	char Buf[] = {0, 1, 2, 3, 4, 5, 6, 7};
	memcpy(&Buf[1], &Buf[3], 4);
	Assert(Buf[0] == 0);
	Assert(Buf[1] == 3);
	Assert(Buf[2] == 4);
	Assert(Buf[3] == 5);
	Assert(Buf[4] == 6);
	Assert(Buf[5] == 5);
	Assert(Buf[6] == 6);
	Assert(Buf[7] == 7);
}

TEST(memcpy, IntersectingSrcDest)
{
	char Buf[] = {0, 1, 2, 3, 4, 5, 6, 7};
	memcpy(&Buf[3], &Buf[1], 4);
	Assert(Buf[0] == 0);
	Assert(Buf[1] == 1);
	Assert(Buf[2] == 2);
	Assert(Buf[3] == 1);
	Assert(Buf[4] == 2);
	Assert(Buf[5] == 1);
	Assert(Buf[6] == 2);
	Assert(Buf[7] == 7);
}

TEST(memmove, ZeroSizeNop)
{
	char Buf[] = {0, 1, 2, 3, 4, 5, 6, 7};
	memmove(&Buf[1], &Buf[3], 0);
	Assert(Buf[0] == 0);
	Assert(Buf[1] == 1);
	Assert(Buf[2] == 2);
	Assert(Buf[3] == 3);
	Assert(Buf[4] == 4);
	Assert(Buf[5] == 5);
	Assert(Buf[6] == 6);
	Assert(Buf[7] == 7);
}

TEST(memmove, IntersectingDestSrc)
{
	char Buf[] = {0, 1, 2, 3, 4, 5, 6, 7};
	memmove(&Buf[1], &Buf[3], 4);
	Assert(Buf[0] == 0);
	Assert(Buf[1] == 3);
	Assert(Buf[2] == 4);
	Assert(Buf[3] == 5);
	Assert(Buf[4] == 6);
	Assert(Buf[5] == 5);
	Assert(Buf[6] == 6);
	Assert(Buf[7] == 7);
}

TEST(memmove, IntersectingSrcDest)
{
	char Buf[] = {0, 1, 2, 3, 4, 5, 6, 7};
	memmove(&Buf[3], &Buf[1], 4);
	Assert(Buf[0] == 0);
	Assert(Buf[1] == 1);
	Assert(Buf[2] == 2);
	Assert(Buf[3] == 1);
	Assert(Buf[4] == 2);
	Assert(Buf[5] == 3);
	Assert(Buf[6] == 4);
	Assert(Buf[7] == 7);
}

TEST(memcmp, ZeroSizeEqual)
{
	char Buf[] = {0, 0xFF, 0, 0xFE};
	s32	 Cmp   = memcmp(&Buf[0], &Buf[2], 0);
	Assert(!Cmp);
}

TEST(memcmp, AEqualB)
{
	char Buf[] = {0, 0xFF, 0, 0xFF};
	s32	 Cmp   = memcmp(&Buf[0], &Buf[2], 2);
	Assert(!Cmp);
}

TEST(memcmp, AGreaterThanB)
{
	char Buf[] = {0, 0xFF, 0, 0xFE};
	s32	 Cmp   = memcmp(&Buf[0], &Buf[2], 2);
	Assert(Cmp > 0);
}

TEST(memcmp, ALessThanB)
{
	char Buf[] = {0, 0xFE, 0, 0xFF};
	s32	 Cmp   = memcmp(&Buf[0], &Buf[2], 2);
	Assert(Cmp < 0);
}
