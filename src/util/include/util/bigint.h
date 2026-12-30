/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <shared.h>

// TODO: We can track the number of 0-words at the beginning and only write the
// words after to memory, saving space.

typedef struct bigint {
	usize WordCount;
	union {
		uhalf *Words;
		shalf *SWords;
		shalf  Word;
	};
} bigint;

api(util) bigint BigInt(shalf Value);
api(util) bigint BigInt_SAllocate(usize WordCount);
api(util) bigint BigInt_SInit(usize WordCount, ...);
api(util) bigint BigInt_SScalar(ssize Value);
api(util) bigint BigInt_SCopy(bigint A);
api(util) b08 BigInt_IsZero(bigint A);
api(util) b08 BigInt_IsNegative(bigint A);
api(util) bigint BigInt_Flatten(bigint A);
api(util) bigint
BigInt_Splice(bigint *A, usize FromInclusive, usize ToExclusive);
api(util) bigint BigInt_SInvert(bigint A);
api(util) bigint BigInt_SAnd(bigint A, bigint B);
api(util) bigint BigInt_SOr(bigint A, bigint B);
api(util) bigint BigInt_SXor(bigint A, bigint B);
api(util) bigint BigInt_SShift(bigint A, ssize ShiftBy);
api(util) bigint BigInt_SAdd(bigint A, bigint B);
api(util) bigint BigInt_SSub(bigint A, bigint B);
api(util) bigint BigInt_SAbs(bigint A);
api(util) bigint BigInt_SNegate(bigint A);
api(util) bigint BigInt_SMul(bigint A, bigint B);
api(util) void BigInt_SDivRem(bigint A, bigint B, bigint *Quot, bigint *Rem);
api(util) bigint BigInt_SDiv(bigint A, bigint B);
api(util) bigint BigInt_SRem(bigint A, bigint B);
api(util) s08 BigInt_Compare(bigint A, bigint B);
api(util) ssize BigInt_ToInt(bigint A);
api(util) void BigInt_Print(bigint A);
