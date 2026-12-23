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

exported bigint BigInt(shalf Value);
exported bigint BigInt_SAllocate(usize WordCount);
exported bigint BigInt_SInit(usize WordCount, ...);
exported bigint BigInt_SScalar(ssize Value);
exported bigint BigInt_SCopy(bigint A);
exported b08 BigInt_IsZero(bigint A);
exported b08 BigInt_IsNegative(bigint A);
exported bigint BigInt_Flatten(bigint A);
exported bigint
BigInt_Splice(bigint *A, usize FromInclusive, usize ToExclusive);
exported bigint BigInt_SInvert(bigint A);
exported bigint BigInt_SAnd(bigint A, bigint B);
exported bigint BigInt_SOr(bigint A, bigint B);
exported bigint BigInt_SXor(bigint A, bigint B);
exported bigint BigInt_SShift(bigint A, ssize ShiftBy);
exported bigint BigInt_SAdd(bigint A, bigint B);
exported bigint BigInt_SSub(bigint A, bigint B);
exported bigint BigInt_SAbs(bigint A);
exported bigint BigInt_SNegate(bigint A);
exported bigint BigInt_SMul(bigint A, bigint B);
exported void BigInt_SDivRem(bigint A, bigint B, bigint *Quot, bigint *Rem);
exported bigint BigInt_SDiv(bigint A, bigint B);
exported bigint BigInt_SRem(bigint A, bigint B);
exported s08 BigInt_Compare(bigint A, bigint B);
exported ssize BigInt_ToInt(bigint A);
exported void BigInt_Print(bigint A);
