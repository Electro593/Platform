/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <shared.h>

// clang-format off
#define BIGINT_TESTS                                                          \
	TEST(BigInt, ConstructsPositives, (                                       \
		bigint Result = BigInt(123);                                          \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == 123);                                           \
	))                                                                        \
	TEST(BigInt, ConstructsNegatives, (                                       \
		bigint Result = BigInt(SHALF_MIN);                                    \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == SHALF_MIN);                                     \
	))                                                                        \
	TEST(BigInt_SAllocate, AllocatesAndSetsWordCount, (                       \
		bigint Result = BigInt_SAllocate(4);                                  \
		Assert(Result.WordCount == 4);                                        \
		Assert(Result.Words + 4 == Stack_GetCursor());                        \
	))                                                                        \
	TEST(BigInt_SAllocate, ReturnsEmptyForZeroWords, (                        \
		vptr Cursor = Stack_GetCursor();                                      \
		bigint Result = BigInt_SAllocate(0);                                  \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == 0);                                             \
		Assert(Stack_GetCursor() == Cursor);                                  \
	))                                                                        \
	TEST(BigInt_SInit, InitializesWithVarargs, (                              \
        bigint Result = BigInt_SInit(3, 1, 5, -8);                            \
        Assert(Result.WordCount == 3);                                        \
        Assert(Result.Words[0] == 1);                                         \
        Assert(Result.Words[1] == 5);                                         \
        Assert(Result.Words[2] == -8);                                        \
	))                                                                        \
	TEST(BigInt_SScalar, ConstructsWhenHalfSize, (                            \
		bigint Result = BigInt_SScalar(S32_MIN);                              \
		Assert(Result.WordCount == 0);                                        \
	))                                                                        \
	TEST(BigInt_SScalar, AllocatesWhenFullSize, (                             \
		bigint Result = BigInt_SScalar((1234ll << UHALF_BITS) | UHALF_MAX);   \
		Assert(Result.WordCount == 2);                                        \
		Assert(Result.Words[0] == UHALF_MAX);                                 \
		Assert(Result.Words[1] == 1234);                                      \
	))                                                                        \
	TEST(BigInt_SCopy, ReturnsAllocatedCopy, (                                \
		bigint Source = BigInt_SInit(3, 100, 200, 300);                       \
		bigint Result = BigInt_SCopy(Source);                                 \
		Assert(Result.WordCount == 3);                                        \
		Assert(Mem_Cmp(Result.Words, Source.Words, 3 * sizeof(uhalf)) == 0);  \
		Assert(Source.Words + 6 == Stack_GetCursor());                        \
	))                                                                        \
	TEST(BigInt_SCopy, ReturnsWordOnZeroCount, (                              \
		vptr Cursor = Stack_GetCursor();                                      \
		bigint Source = BigInt(312);                                          \
		bigint Result = BigInt_SCopy(Source);                                 \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == Source.Word);                                   \
		Assert(Stack_GetCursor() == Cursor);                                  \
	))                                                                        \
	TEST(BigInt_SCopy, ReturnsWordOnOneCount, (                               \
		bigint Source = BigInt_SInit(1, 333);                                 \
		bigint Result = BigInt_SCopy(Source);                                 \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == Source.SWords[0]);                              \
		Assert(Source.Words + 1 == Stack_GetCursor());                        \
	))                                                                        \
	TEST(BigInt_IsZero, ChecksWordOnZeroCount, (                              \
		Assert(BigInt_IsZero(BigInt(0)));                                     \
		Assert(!BigInt_IsZero(BigInt(1)));                                    \
	))                                                                        \
	TEST(BigInt_IsZero, ChecksAllWordsOnMultiCount, (                         \
		bigint Source = BigInt_SInit(3, 0, 0, 0);                             \
		Assert(BigInt_IsZero(Source));                                        \
		Source.Words[1] = 1;                                                  \
		Assert(!BigInt_IsZero(Source));                                       \
	))                                                                        \
	TEST(BigInt_IsNegative, ChecksWordOnZeroCount, (                          \
		Assert(BigInt_IsNegative(BigInt(-23)));                               \
		Assert(!BigInt_IsNegative(BigInt(0)));                                \
	))                                                                        \
	TEST(BigInt_IsNegative, ChecksAllWordsOnMultiCount, (                     \
		bigint Source = BigInt_SInit(3, 0, 0, 0);                             \
		Assert(!BigInt_IsNegative(Source));                                   \
		Source.SWords[2] = SHALF_MIN;                                         \
		Assert(BigInt_IsNegative(Source));                                    \
	))                                                                        \
	TEST(BigInt_Flatten, NoChangeForZeroCount, (                              \
		bigint Result = BigInt_Flatten(BigInt(3));                            \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == 3);                                             \
	))                                                                        \
	TEST(BigInt_Flatten, FlattensUnnecessarySignExtensions, (                 \
		bigint Source = BigInt_SInit(5, -32, 0, -35, -1, -1);                 \
		Assert(BigInt_Flatten(Source).WordCount == 3);                        \
		Source.SWords[3] = 3;                                                 \
		Assert(BigInt_Flatten(Source).WordCount == 5);                        \
	))                                                                        \
	TEST(BigInt_Flatten, FlattensUnnecessaryZeroes, (                         \
		bigint Source = BigInt_SInit(5, -32, 0, 35, 0, 0);                    \
		Assert(BigInt_Flatten(Source).WordCount == 3);                        \
		Source.Words[3] = UHALF_MAX;                                          \
		Assert(BigInt_Flatten(Source).WordCount == 5);                        \
	))                                                                        \
	TEST(BigInt_Splice, SplicesCorrectly, (                                   \
		bigint Source = BigInt_SInit(5, -32, 0, 35, 0, 0);                    \
		bigint Result = BigInt_Splice(&Source, 1, 4);                         \
		Assert(Result.WordCount == 3);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Assert(Result.SWords[1] == 35);                                       \
		Assert(Result.SWords[2] == 0);                                        \
	))                                                                        \
	TEST(BigInt_Splice, TruncatesIfOverflow, (                                \
		bigint Source = BigInt_SInit(2, -32, 35);                             \
		bigint Result = BigInt_Splice(&Source, 1, 3);                         \
		Assert(Result.WordCount == 1);                                        \
		Assert(Result.SWords == Source.SWords+1);                             \
	))                                                                        \
	TEST(BigInt_Splice, ReturnsSignIfEmpty, (                                 \
		bigint Source = BigInt(-2);                                           \
		bigint Result = BigInt_Splice(&Source, 1, 2);                         \
		Assert(Result.WordCount == 1);                                        \
		Assert(Result.SWords[0] == -1);                                       \
		Source = BigInt(4);                                                   \
		Result = BigInt_Splice(&Source, 1, 2);                                \
		Assert(Result.WordCount == 1);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Result = BigInt_Splice(&Source, 0, 0);                                \
		Assert(Result.WordCount == 1);                                        \
		Assert(Result.SWords[0] == 0);                                        \
	))                                                                        \
	TEST(BigInt_SAnd, ANDsCorrectly, (                                        \
		bigint A = BigInt_SInit(2, 0x29482715, 0x80192747);                   \
		bigint B = BigInt_SInit(3, 0x81ACD923, 0x1A1A1A1A, 0x20400970);       \
		bigint Result = BigInt_SAnd(A, B);                                    \
		Assert(Result.WordCount == 3);                                        \
		Assert(Result.SWords[0] == (A.SWords[0] & B.SWords[0]));              \
		Assert(Result.SWords[1] == (A.SWords[1] & B.SWords[1]));              \
		Assert(Result.SWords[2] == B.SWords[2]);                              \
	))                                                                        \
	TEST(BigInt_SOr, ORsCorrectly, (                                          \
		bigint A = BigInt_SInit(2, 0x29482715, 0x80192747);                   \
		bigint B = BigInt_SInit(3, 0x81ACD923, 0x1A1A1A1A, 0x20400970);       \
		bigint Result = BigInt_SOr(A, B);                                     \
		Assert(Result.WordCount == 2);                                        \
		Assert(Result.SWords[0] == (A.SWords[0] | B.SWords[0]));              \
		Assert(Result.SWords[1] == (A.SWords[1] | B.SWords[1]));              \
	))                                                                        \
	TEST(BigInt_SXor, XORsCorrectly, (                                        \
		bigint A = BigInt_SInit(2, 0x29482715, 0x80192747);                   \
		bigint B = BigInt_SInit(3, 0, -1, 0x20400970);                        \
		bigint Result = BigInt_SXor(A, B);                                    \
		Assert(Result.WordCount == 3);                                        \
		Assert(Result.SWords[0] == (A.SWords[0] ^ B.SWords[0]));              \
		Assert(Result.SWords[1] == (A.SWords[1] ^ B.SWords[1]));              \
		Assert(Result.SWords[2] == ~B.SWords[2]);                             \
	))                                                                        \
	TEST(BigInt_SInvert, InvertsCorrectly, (                                  \
		bigint Source = BigInt_SInit(4, 0, -1, SHALF_MAX, SHALF_MIN);         \
		bigint Result = BigInt_SInvert(Source);                               \
		Assert(Result.WordCount == 4);                                        \
		Assert(Result.SWords[0] == -1);                                       \
		Assert(Result.SWords[1] == 0);                                        \
		Assert(Result.SWords[2] == SHALF_MIN);                                \
		Assert(Result.SWords[3] == SHALF_MAX);                                \
	))                                                                        \
	TEST(BigInt_SShift, ReturnsSourceOnZeroShift, (                           \
		bigint Source = BigInt_SInit(2, 1, 0);                                \
		bigint Result = BigInt_SShift(Source, 0);                             \
		Assert(Result.WordCount == 1);                                        \
		Assert(Result.Words == Source.Words);                                 \
	))                                                                        \
	TEST(BigInt_SShift, ShiftsRightMultipleWords, (                           \
		bigint Source = BigInt_SInit(3, 0, 0, 64);                            \
		bigint Result = BigInt_SShift(Source, -SHALF_BITS - 2);               \
		Assert(Result.WordCount == 2);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Assert(Result.SWords[1] == 16);                                       \
		Source.SWords[2] = -64;                                               \
		Result = BigInt_SShift(Source, -(SHALF_BITS * 3));                    \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == -1);                                            \
	))                                                                        \
	TEST(BigInt_SShift, ShiftsRightWordBoundary, (                            \
		bigint Source = BigInt_SInit(3, 0, 1, 0);                             \
		bigint Result = BigInt_SShift(Source, -1);                            \
		Assert(Result.WordCount == 2);                                        \
		Assert(Result.SWords[0] == SHALF_MIN);                                \
		Assert(Result.SWords[1] == 0);                                        \
		Source.SWords[1] = SHALF_MIN;                                         \
		Result = BigInt_SShift(Source, -SHALF_BITS + 1);                      \
		Assert(Result.WordCount == 2);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Assert(Result.SWords[1] == 1);                                        \
	))                                                                        \
	TEST(BigInt_SShift, ShiftsLeftMultipleWords, (                            \
		bigint Source = BigInt_SInit(2, 0, 16);                               \
		bigint Result = BigInt_SShift(Source, SHALF_BITS + 2);                \
		Assert(Result.WordCount == 3);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Assert(Result.SWords[1] == 0);                                        \
		Assert(Result.SWords[2] == 64);                                       \
		Source.SWords[1] = -16;                                               \
		Result = BigInt_SShift(Source, SHALF_BITS);                           \
		Assert(Result.WordCount == 3);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Assert(Result.SWords[1] == 0);                                        \
		Assert(Result.SWords[2] == -16);                                      \
	))                                                                        \
	TEST(BigInt_SShift, ShiftsLeftWordBoundary, (                             \
		bigint Source = BigInt_SInit(2, SHALF_MIN, 0);                        \
		bigint Result = BigInt_SShift(Source, 1);                             \
		Assert(Result.WordCount == 2);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Assert(Result.SWords[1] == 1);                                        \
		Source.SWords[0] = 1;                                                 \
		Result = BigInt_SShift(Source, SHALF_BITS - 1);                       \
		Assert(Result.WordCount == 2);                                        \
		Assert(Result.SWords[0] == SHALF_MIN);                                \
		Assert(Result.SWords[1] == 0);                                        \
	))                                                                        \
	TEST(BigInt_SShift, HandlesFullWordSignedOverflow, (                      \
		bigint A = BigInt_SInit(2, 0x8AC722FE, 0);                            \
		bigint Result = BigInt_SShift(A, SHALF_BITS);                         \
		Assert(Result.WordCount == 3);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Assert(Result.SWords[1] == 0x8AC722FE);                               \
		Assert(Result.SWords[2] == 0);                                        \
	))                                                                        \
	TEST(BigInt_SShift, HandlesPartialWordSignedOverflow, (                   \
		bigint A = BigInt_SInit(2, 0x8AC722FEu >> 1, 0);                      \
		bigint Result = BigInt_SShift(A, SHALF_BITS + 1);                     \
		Assert(Result.WordCount == 3);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Assert(Result.SWords[1] == 0x8AC722FE);                               \
		Assert(Result.SWords[2] == 0);                                        \
	))                                                                        \
	TEST(BigInt_SAdd, AddsSmallNumbers, (                                     \
		bigint Result = BigInt_SAdd(BigInt(3), BigInt(5));                    \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == 8);                                             \
		Result = BigInt_SAdd(BigInt(4), BigInt(-7));                          \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == -3);                                            \
		Result = BigInt_SAdd(BigInt(-2), BigInt(-9));                         \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == -11);                                           \
	))                                                                        \
	TEST(BigInt_SAdd, UnderflowsCorrectly, (                                  \
		bigint Result = BigInt_SAdd(BigInt(SHALF_MIN), BigInt(-1));           \
		Assert(Result.WordCount == 2);                                        \
		Assert(Result.SWords[0] == SHALF_MAX);                                \
		Assert(Result.SWords[1] == -1);                                       \
	))                                                                        \
	TEST(BigInt_SAdd, OverflowsCorrectly, (                                   \
		bigint Result = BigInt_SAdd(BigInt(SHALF_MAX), BigInt(1));            \
		Assert(Result.WordCount == 2);                                        \
		Assert(Result.SWords[0] == SHALF_MIN);                                \
		Assert(Result.SWords[1] == 0);                                        \
	))                                                                        \
	TEST(BigInt_SAdd, FlattensWhenArgsAreOverlong, (                          \
		bigint A = BigInt_SAllocate(4);                                       \
		A.SWords[0] = 0;                                                      \
		A.SWords[1] = 1;                                                      \
		A.SWords[2] = 0;                                                      \
		A.SWords[3] = 0;                                                      \
		bigint B = BigInt_SAllocate(3);                                       \
		B.SWords[0] = 0;                                                      \
		B.SWords[1] = -1;                                                     \
		B.SWords[2] = -1;                                                     \
		bigint Result = BigInt_SAdd(A, B);                                    \
		Assert(Result.WordCount == 1);                                        \
		Assert(Result.SWords[0] == 0);                                        \
	))                                                                        \
	TEST(BigInt_SSub, SubtractsCorrectly, (                                   \
		bigint A = BigInt_SAllocate(4);                                       \
		A.SWords[0] = 0;                                                      \
		A.SWords[1] = 1;                                                      \
		A.SWords[2] = 0;                                                      \
		A.SWords[3] = 0;                                                      \
		bigint B = BigInt_SAllocate(3);                                       \
		B.SWords[0] = 0;                                                      \
		B.SWords[1] = 1;                                                      \
		B.SWords[2] = 0;                                                      \
		bigint Result = BigInt_SSub(A, B);                                    \
		Assert(Result.WordCount == 1);                                        \
		Assert(Result.SWords[0] == 0);                                        \
	))                                                                        \
	TEST(BigInt_SNegate, NegatesSmallAndLargeNumbers, (                       \
		bigint Result = BigInt_SNegate(BigInt(32));                           \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == -32);                                           \
		bigint Source = BigInt_SAllocate(2);                                  \
		Source.SWords[0] = 1;                                                 \
		Source.SWords[1] = -1;                                                \
		Result = BigInt_SNegate(Source);                                      \
		Assert(Result.WordCount == 2);                                        \
		Assert(Result.SWords[0] == -1);                                       \
		Assert(Result.SWords[1] == 0);                                        \
	))                                                                        \
	TEST(BigInt_SNegate, HandlesZero, (                                       \
		bigint Source = BigInt_SAllocate(3);                                  \
		Source.SWords[0] = 0;                                                 \
		Source.SWords[1] = 0;                                                 \
		Source.SWords[2] = 0;                                                 \
		bigint Result = BigInt_SNegate(Source);                               \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == 0);                                             \
	))                                                                        \
	TEST(BigInt_SNegate, HandlesUnderflow, (                                  \
		bigint Source = BigInt_SAllocate(2);                                  \
		Source.SWords[0] = 0;                                                 \
		Source.SWords[1] = SHALF_MIN;                                         \
		bigint Result = BigInt_SNegate(Source);                               \
		Assert(Result.WordCount == 3);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Assert(Result.SWords[1] == SHALF_MIN);                                \
		Assert(Result.SWords[2] == 0);                                        \
	))                                                                        \
	TEST(BigInt_SAbs, NegatesOrReturnsUnchanged, (                            \
		bigint Result = BigInt_SAbs(BigInt(-3));                              \
		Assert(Result.WordCount == 0);                                        \
		Assert(Result.Word == 3);                                             \
		bigint Source = BigInt_SAllocate(2);                                  \
		Source.SWords[0] = 1;                                                 \
		Source.SWords[1] = 2;                                                 \
		Result = BigInt_SAbs(Source);                                         \
		Assert(Result.WordCount == 2);                                        \
		Assert(Result.SWords == Source.SWords);                               \
	))                                                                        \
	TEST(BigInt_SMul, HandlesSingleWordOverflow, (                            \
		bigint A = BigInt(16);                                                \
		bigint B = BigInt(0x10000000);                                        \
		bigint Result = BigInt_SMul(A, B);                                    \
		Assert(BigInt_Compare(Result, BigInt_SInit(2, 0, 1)) == 0);           \
	))                                                                        \
	TEST(BigInt_SMul, MultipliesMultiWordCorrectly, (                         \
		bigint A = BigInt_SAllocate(2);                                       \
		A.SWords[0] = 0;                                                      \
		A.SWords[1] = 1;                                                      \
		bigint B = BigInt_SAllocate(2);                                       \
		B.SWords[0] = 0;                                                      \
		B.SWords[1] = 1;                                                      \
		bigint Result = BigInt_SMul(A, B);                                    \
		Assert(Result.WordCount == 3);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Assert(Result.SWords[1] == 0);                                        \
		Assert(Result.SWords[2] == 1);                                        \
	))                                                                        \
	TEST(BigInt_SMul, HandlesNegatives, (                                     \
		bigint A = BigInt_SAllocate(2);                                       \
		A.SWords[0] = 0;                                                      \
		A.SWords[1] = 1;                                                      \
		bigint B = BigInt_SAllocate(2);                                       \
		B.SWords[0] = 0;                                                      \
		B.SWords[1] = -2;                                                     \
		bigint Result = BigInt_SMul(A, B);                                    \
		Assert(Result.WordCount == 3);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Assert(Result.SWords[1] == 0);                                        \
		Assert(Result.SWords[2] == -2);                                       \
	))                                                                        \
	TEST(BigInt_SMul, HandlesDoubleNegation, (                                \
		bigint A = BigInt_SAllocate(2);                                       \
		A.SWords[0] = 0;                                                      \
		A.SWords[1] = -3;                                                     \
		bigint B = BigInt_SAllocate(2);                                       \
		B.SWords[0] = 0;                                                      \
		B.SWords[1] = -2;                                                     \
		bigint Result = BigInt_SMul(A, B);                                    \
		Assert(Result.WordCount == 3);                                        \
		Assert(Result.SWords[0] == 0);                                        \
		Assert(Result.SWords[1] == 0);                                        \
		Assert(Result.SWords[2] == 6);                                        \
	))                                                                        \
	TEST(BigInt_SMul, RespectsUnevenSizes, (                                  \
		bigint A = BigInt_SAllocate(7);                                       \
		Mem_Set(A.SWords, 0, sizeof(uhalf) * 6);                              \
		A.SWords[6] = 3;                                                      \
		bigint B = BigInt_SAllocate(3);                                       \
		Mem_Set(B.SWords, 0, sizeof(uhalf) * 2);                              \
		B.SWords[2] = 2;                                                      \
		bigint Result = BigInt_SMul(A, B);                                    \
		Assert(Result.WordCount == 9);                                        \
		Assert(Result.SWords[8] == 6);                                        \
	))                                                                        \
	TEST(BigInt_Compare, ReturnsNegativeForLess, (                            \
		bigint A = BigInt(2);                                                 \
		bigint B = BigInt_SAllocate(2);                                       \
		B.Words[0] = 1;                                                       \
		B.Words[1] = 1;                                                       \
		Assert(BigInt_Compare(A, B) < 0);                                     \
	))                                                                        \
	TEST(BigInt_Compare, ReturnsPositiveForGreater, (                         \
		bigint A = BigInt(2);                                                 \
		bigint B = BigInt_SAllocate(2);                                       \
		B.Words[0] = 1;                                                       \
		B.Words[1] = 0;                                                       \
		Assert(BigInt_Compare(A, B) > 0);                                     \
	))                                                                        \
	TEST(BigInt_Compare, ReturnsZeroForEqual, (                               \
		bigint A = BigInt(2);                                                 \
		bigint B = BigInt_SAllocate(2);                                       \
		B.Words[0] = 1;                                                       \
		B.Words[1] = 0;                                                       \
		Assert(BigInt_Compare(A, B) > 0);                                     \
	))                                                                        \
	TEST(BigInt_ToInt, ReturnsWordOnZeroCount, (                              \
		bigint Source = BigInt(543);                                          \
		ssize Result = BigInt_ToInt(Source);                                  \
		Assert(Result == 543);                                                \
	))                                                                        \
	TEST(BigInt_ToInt, ReturnsWordOnMultiCount, (                             \
		bigint Source = BigInt_SAllocate(2);                                  \
		Source.SWords[0] = -345;                                              \
		Source.SWords[1] = -1;                                                \
		ssize Result = BigInt_ToInt(Source);                                  \
		Assert(Result == -345);                                               \
	))                                                                        \
	TEST(BigInt_ToInt, CoalescesTwoWords, (                                   \
		bigint Source = BigInt_SAllocate(2);                                  \
		Source.SWords[0] = 0;                                                 \
		Source.SWords[1] = 1;                                                 \
		ssize Result = BigInt_ToInt(Source);                                  \
		Assert(Result == (1ull << SHALF_BITS));                               \
	))                                                                        \
	//
// clang-format on
