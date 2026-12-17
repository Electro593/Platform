/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <platform/platform.h>
#include <shared.h>
#include <util/bigint.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <util/string.h>

bigint
BigInt(shalf Value)
{
	bigint Result;
	Result.WordCount = 0;
	Result.Word		 = Value;
	return Result;
}

bigint
BigInt_SAllocate(usize WordCount)
{
	if (!WordCount) return BigInt(0);
	bigint Result;
	Result.WordCount = WordCount;
	Result.Words	 = Stack_Allocate(WordCount * sizeof(uhalf));
	return Result;
}

bigint
BigInt_SInit(usize WordCount, ...)
{
	Assert(WordCount >= 1);

	bigint Result = BigInt_SAllocate(WordCount);

	va_list Args;
	VA_Start(Args, WordCount);

	for (usize I = 0; I < WordCount - 1; I++)
		Result.Words[I] = VA_Next(Args, uhalf);
	Result.Words[WordCount - 1] = VA_Next(Args, shalf);

	VA_End(Args);

	return Result;
}

bigint
BigInt_SScalar(ssize Value)
{
	if (Value >= SHALF_MIN && Value <= SHALF_MAX) return BigInt(Value);
	return BigInt_SInit(
		2,
		(usize) Value & UHALF_MAX,
		(usize) Value >> UHALF_BITS
	);
}

bigint
BigInt_SCopy(bigint A)
{
	if (!A.WordCount) return BigInt(A.Word);
	if (A.WordCount == 1) return BigInt(A.SWords[0]);
	bigint Result = BigInt_SAllocate(A.WordCount);
	Mem_Cpy(Result.Words, A.Words, A.WordCount * sizeof(uhalf));
	return Result;
}

bigint
BigInt_Flatten(bigint A)
{
	if (!A.WordCount) return A;

	while (A.WordCount >= 2) {
		shalf W	  = A.SWords[A.WordCount - 1];
		uhalf Bit = A.Words[A.WordCount - 2] >> (UHALF_BITS - 1);
		if ((W == -1 && Bit) || (W == 0 && !Bit)) A.WordCount--;
		else break;
	}

	return A;
}

b08
BigInt_IsZero(bigint A)
{
	if (!A.WordCount) return A.Word == 0;
	for (usize I = 0; I < A.WordCount; I++)
		if (A.Words[I]) return FALSE;
	return TRUE;
}

b08
BigInt_IsNegative(bigint A)
{ return (A.WordCount ? A.SWords[A.WordCount - 1] : A.Word) < 0; }

static shalf BigIntBackingZero		  = 0;
static shalf BigIntBackingNegativeOne = -1;

bigint
BigInt_Splice(bigint *A, usize FromInclusive, usize ToExclusive)
{
	bigint Result = *A;
	if (!A->WordCount) {
		Result.WordCount = 1;
		Result.SWords	 = &A->Word;
	}

	if (FromInclusive >= ToExclusive || FromInclusive >= Result.WordCount) {
		Result.SWords	 = BigInt_IsNegative(Result) ? &BigIntBackingNegativeOne
													 : &BigIntBackingZero;
		Result.WordCount = 1;
	} else {
		Result.SWords	 += FromInclusive;
		Result.WordCount  = MIN(ToExclusive, Result.WordCount) - FromInclusive;
	}

	return Result;
}

bigint
BigInt_SAnd(bigint A, bigint B)
{
	bigint AP = BigInt_Flatten(A);
	bigint BP = BigInt_Flatten(B);
	if (!AP.WordCount) AP.SWords = &A.Word, AP.WordCount = 1;
	if (!BP.WordCount) BP.SWords = &B.Word, BP.WordCount = 1;

	usize AC = BigInt_IsNegative(AP) ? UHALF_MAX : 0;
	usize BC = BigInt_IsNegative(BP) ? UHALF_MAX : 0;

	usize Count = MAX(AP.WordCount, BP.WordCount);
	usize AW, BW, DW;

	bigint Result = BigInt(0);
	for (usize I = 0; I < Count; I++) {
		AW = I < AP.WordCount ? AP.Words[I] : AC;
		BW = I < BP.WordCount ? BP.Words[I] : BC;
		DW = AW & BW;

		if (!I) {
			Result = BigInt(DW & UHALF_MAX);
			continue;
		}
		if (I == 1) {
			shalf First		 = Result.Word;
			Result			 = BigInt_SAllocate(Count);
			Result.SWords[0] = First;
		}

		Result.Words[I] = DW & UHALF_MAX;
	}

	return BigInt_Flatten(Result);
}

bigint
BigInt_SOr(bigint A, bigint B)
{
	bigint AP = BigInt_Flatten(A);
	bigint BP = BigInt_Flatten(B);
	if (!AP.WordCount) AP.SWords = &A.Word, AP.WordCount = 1;
	if (!BP.WordCount) BP.SWords = &B.Word, BP.WordCount = 1;

	usize AC = BigInt_IsNegative(AP) ? UHALF_MAX : 0;
	usize BC = BigInt_IsNegative(BP) ? UHALF_MAX : 0;

	usize Count = MAX(AP.WordCount, BP.WordCount);
	usize AW, BW, DW;

	bigint Result = BigInt(0);
	for (usize I = 0; I < Count; I++) {
		AW = I < AP.WordCount ? AP.Words[I] : AC;
		BW = I < BP.WordCount ? BP.Words[I] : BC;
		DW = AW | BW;

		if (!I) {
			Result = BigInt(DW & UHALF_MAX);
			continue;
		}
		if (I == 1) {
			shalf First		 = Result.Word;
			Result			 = BigInt_SAllocate(Count);
			Result.SWords[0] = First;
		}

		Result.Words[I] = DW & UHALF_MAX;
	}

	return BigInt_Flatten(Result);
}

bigint
BigInt_SXor(bigint A, bigint B)
{
	bigint AP = BigInt_Flatten(A);
	bigint BP = BigInt_Flatten(B);
	if (!AP.WordCount) AP.SWords = &A.Word, AP.WordCount = 1;
	if (!BP.WordCount) BP.SWords = &B.Word, BP.WordCount = 1;

	usize AC = BigInt_IsNegative(AP) ? UHALF_MAX : 0;
	usize BC = BigInt_IsNegative(BP) ? UHALF_MAX : 0;

	usize Count = MAX(AP.WordCount, BP.WordCount);
	usize AW, BW, DW;

	bigint Result = BigInt(0);
	for (usize I = 0; I < Count; I++) {
		AW = I < AP.WordCount ? AP.Words[I] : AC;
		BW = I < BP.WordCount ? BP.Words[I] : BC;
		DW = AW ^ BW;

		if (!I) {
			Result = BigInt(DW & UHALF_MAX);
			continue;
		}
		if (I == 1) {
			shalf First		 = Result.Word;
			Result			 = BigInt_SAllocate(Count);
			Result.SWords[0] = First;
		}

		Result.Words[I] = DW & UHALF_MAX;
	}

	return BigInt_Flatten(Result);
}

bigint
BigInt_SInvert(bigint A)
{ return BigInt_SXor(A, BigInt(-1)); }

bigint
BigInt_SShift(bigint A, ssize ShiftBy)
{
	if (ShiftBy == 0 || BigInt_IsZero(A)) return BigInt_Flatten(A);

	bigint AP = BigInt_Flatten(A);
	if (!AP.WordCount) AP.SWords = &A.Word, AP.WordCount = 1;

	usize AC = BigInt_IsNegative(AP) ? USIZE_MAX : 0;

	ssize WordsBy = ShiftBy / (ssize) UHALF_BITS;
	ssize BitsBy  = ShiftBy % (ssize) UHALF_BITS;
	if ((ssize) AP.WordCount + WordsBy <= 0) return BigInt(AC);

	shalf Msb;
	uhalf MsbMask =
		AC ? ~AP.Words[AP.WordCount - 1] : AP.Words[AP.WordCount - 1];
	if (!Intrin_BitScanReverse((uhalf *) &Msb, MsbMask)) Msb = -1;
	Msb++;

	uhalf  AH, AL, DW;
	ssize  I, J, Count;
	bigint Result;

	if (ShiftBy < 0) {
		Count = (ssize) AP.WordCount + WordsBy - (BitsBy <= -Msb - 1);
		if (!Count) return BigInt(AC);

		for (I = 0; I < Count; I++) {
			J  = I - WordsBy;
			AH = J + 1 >= 0 && (usize) (J + 1) < AP.WordCount ? AP.Words[J + 1]
															  : AC;
			AL = J >= 0 && (usize) J < AP.WordCount ? AP.Words[J] : AC;
			DW = (AH << (UHALF_BITS - -BitsBy)) | (AL >> -BitsBy);

			if (!I) {
				if (Count == 1) return BigInt(DW);
				else Result = BigInt_SAllocate(Count);
			}

			Result.Words[I] = DW;
		}
	} else {
		Count = (ssize) AP.WordCount + WordsBy + (BitsBy >= UHALF_BITS - Msb);

		for (I = 0; I < Count; I++) {
			J  = I - WordsBy;
			AH = J < 0 ? 0 : AP.Words[J];
			if (BitsBy) {
				AL = J - 1 < 0 ? 0 : AP.Words[J - 1];
				DW = (AH << BitsBy) | (AL >> (UHALF_BITS - BitsBy));
			} else DW = AH;

			if (!I) {
				if (Count == 1) return BigInt(DW);
				else Result = BigInt_SAllocate(Count);
			}

			Result.Words[I] = DW;
		}
	}

	return BigInt_Flatten(Result);
}

bigint
BigInt_SAdd(bigint A, bigint B)
{
	bigint AP = BigInt_Flatten(A);
	bigint BP = BigInt_Flatten(B);
	if (!AP.WordCount) AP.SWords = &A.Word, AP.WordCount = 1;
	if (!BP.WordCount) BP.SWords = &B.Word, BP.WordCount = 1;

	usize AC = BigInt_IsNegative(AP) ? UHALF_MAX : 0;
	usize BC = BigInt_IsNegative(BP) ? UHALF_MAX : 0;

	usize Count = MAX(AP.WordCount, BP.WordCount);
	usize Carry = 0, AW, BW, DW;

	bigint Result = BigInt(0);
	for (usize I = 0; I < Count + 1; I++) {
		AW	   = I < AP.WordCount ? AP.Words[I] : AC;
		BW	   = I < BP.WordCount ? BP.Words[I] : BC;
		DW	   = AW + BW + Carry;
		Carry  = DW >> UHALF_BITS;
		DW	  &= UHALF_MAX;

		if (I == Count) {
			usize Bit = (I == 1 ? (uhalf) Result.Word : Result.Words[I - 1])
					 >> (UHALF_BITS - 1);
			if ((DW == UHALF_MAX && Bit) || (DW == 0 && !Bit)) {
				if (Result.WordCount) Result.WordCount = Count;
				break;
			}
		}

		if (!I) {
			Result = BigInt(DW);
			continue;
		}
		if (I == 1) {
			shalf First		 = Result.Word;
			Result			 = BigInt_SAllocate(Count + 1);
			Result.SWords[0] = First;
		}

		Result.Words[I] = DW;
	}

	return BigInt_Flatten(Result);
}

bigint
BigInt_SSub(bigint A, bigint B)
{
	bigint AP = BigInt_Flatten(A);
	bigint BP = BigInt_Flatten(B);
	if (!AP.WordCount) AP.SWords = &A.Word, AP.WordCount = 1;
	if (!BP.WordCount) BP.SWords = &B.Word, BP.WordCount = 1;

	usize AC = BigInt_IsNegative(AP) ? UHALF_MAX : 0;
	usize BC = BigInt_IsNegative(BP) ? UHALF_MAX : 0;

	usize Count = MAX(AP.WordCount, BP.WordCount);
	usize Carry = 1, AW, BW, DW;

	bigint Result = BigInt(0);
	for (usize I = 0; I < Count + 1; I++) {
		AW	   = I < AP.WordCount ? AP.Words[I] : AC;
		BW	   = I < BP.WordCount ? BP.Words[I] : BC;
		DW	   = AW + (~BW & UHALF_MAX) + Carry;
		Carry  = DW >> UHALF_BITS;
		DW	  &= UHALF_MAX;

		if (I == Count) {
			usize Bit = (I == 1 ? (uhalf) Result.Word : Result.Words[I - 1])
					 >> (UHALF_BITS - 1);
			if ((DW == UHALF_MAX && Bit) || (DW == 0 && !Bit)) {
				if (Result.WordCount) Result.WordCount = Count;
				break;
			}
		}

		if (!I) {
			Result = BigInt(DW);
			continue;
		}
		if (I == 1) {
			shalf First		 = Result.Word;
			Result			 = BigInt_SAllocate(Count + 1);
			Result.SWords[0] = First;
		}

		Result.Words[I] = DW;
	}

	return BigInt_Flatten(Result);
}

bigint
BigInt_SNegate(bigint A)
{
	bigint AP = BigInt_Flatten(A);
	if (AP.WordCount == 0) return BigInt_SScalar(-(ssize) AP.Word);
	if (AP.WordCount == 1) return BigInt_SScalar(-(ssize) AP.Words[0]);
	if (BigInt_IsZero(AP)) return BigInt(0);

	bigint Result	  = BigInt_SAllocate(AP.WordCount + 1);
	b08	   IsNegative = AP.SWords[AP.WordCount - 1] < 0;

	usize C = 1;
	for (usize I = 0; I < AP.WordCount; I++) {
		usize D			= (~AP.Words[I] & UHALF_MAX) + C;
		C				= D >> UHALF_BITS;
		Result.Words[I] = D & UHALF_MAX;
	}

	usize D = Result.Words[AP.WordCount] = IsNegative ? C : C ? 0 : UHALF_MAX;
	usize HasSign = Result.Words[AP.WordCount - 1] >> (UHALF_BITS - 1);
	if ((D == UHALF_MAX && HasSign) || (D == 0 && !HasSign)) Result.WordCount--;

	return Result;
}

bigint
BigInt_SAbs(bigint A)
{ return BigInt_IsNegative(A) ? BigInt_SNegate(A) : A; }

bigint
BigInt_SMul(bigint A, bigint B)
{
	bigint AP = BigInt_Flatten(A);
	bigint BP = BigInt_Flatten(B);

	if (!AP.WordCount) {
		if (AP.Word == 1) return BP;
		if (AP.Word == 0) return BigInt(0);
		if (AP.Word == -1) return BigInt_SNegate(BP);
		if (!BP.WordCount) return BigInt_SScalar(AP.Word * (ssize) BP.Word);
		AP.SWords = &A.Word;
		AP.WordCount++;
	}

	if (!BP.WordCount) {
		if (BP.Word == 1) return AP;
		if (BP.Word == 0) return BigInt(0);
		if (BP.Word == -1) return BigInt_SNegate(AP);
		BP.SWords = &B.Word;
		BP.WordCount++;
	}

	Stack_Push();

	b08 Negated	   = FALSE;
	b08 IsNegative = FALSE;
	if (BigInt_IsNegative(AP)) {
		AP		   = BigInt_SNegate(AP);
		IsNegative = !IsNegative;
		Negated	   = TRUE;
	}
	if (BigInt_IsNegative(BP)) {
		BP		   = BigInt_SNegate(BP);
		IsNegative = !IsNegative;
		Negated	   = TRUE;
	}
	if (!Negated) Stack_Pop();

	bigint Product = BigInt_SAllocate(AP.WordCount + BP.WordCount + 1);
	Mem_Set(Product.Words, 0, Product.WordCount * sizeof(uhalf));

	for (usize I = 0; I < BP.WordCount; I++) {
		usize P = 0;
		for (usize J = 0; J < AP.WordCount; J++) {
			P += AP.Words[J] * (usize) BP.Words[I];
			P += Product.Words[I + J];

			Product.Words[I + J] = P & UHALF_MAX;

			P >>= UHALF_BITS;
		}
		Product.Words[I + AP.WordCount] = P;
	}

	if (IsNegative) Product = BigInt_SNegate(Product);
	else Product = BigInt_Flatten(Product);

	if (Negated) {
		Stack_Pop();
		vptr OldWords = Product.Words;
		Product.Words = Stack_Allocate(Product.WordCount * sizeof(uhalf));
		Mem_Cpy(Product.Words, OldWords, Product.WordCount * sizeof(uhalf));
	}

	return Product;
}

void
BigInt_DivideUnsignedSingleWord(
	bigint	A,
	bigint	B,
	bigint *QuotOut,
	bigint *RemOut
)
{
	Assert(B.WordCount == 1);

	if (QuotOut) {
		*QuotOut = BigInt_SAllocate(A.WordCount);
		Mem_Set(QuotOut->Words, 0, QuotOut->WordCount * sizeof(uhalf));
	}

	Stack_Push();

	bigint U  = BigInt_SCopy(A);
	usize  VW = B.Words[0];

	for (usize I = A.WordCount; I > 0; I--) {
		usize UWH = I < A.WordCount ? U.Words[I] : 0;
		usize UWL = U.Words[I - 1];
		usize UW  = (UWH << UHALF_BITS) | UWL;
		usize Q	  = UW / VW;
		usize R	  = UW % VW;

		U.Words[I - 1] = R;
		if (QuotOut) QuotOut->Words[I - 1] = Q;
	}

	if (RemOut) *RemOut = BigInt(U.Words[0]);

	Stack_Pop();
}

// CREDIT: https://skanthak.hier-im-netz.de/division.html
void
BigInt_DivideUnsignedMultiWord(
	bigint	A,
	bigint	B,
	bigint *QuotOut,
	bigint *RemOut
)
{
	// Since A and B are expected to be flattened multiword positive
	// numbers, there won't be any leading zeroes or 0-counts that we need
	// to consider.

	if (QuotOut) {
		*QuotOut = BigInt_SAllocate(A.WordCount - B.WordCount + 1);
		Mem_Set(QuotOut->Words, 0, QuotOut->WordCount * sizeof(uhalf));
	}
	if (RemOut) {
		*RemOut = BigInt_SAllocate(B.WordCount + 1);
		Mem_Set(RemOut->Words, 0, RemOut->WordCount * sizeof(uhalf));
	}

	Stack_Push();

	// Obtain the normalization shift, e.g. the number of bits B[n-1] needs
	// to be shifted by until the leading bit is set.
	u32	  NormShift;
	uhalf BTop = B.Words[B.WordCount - 1];
	Intrin_BitScanReverse(&NormShift, BTop);
	NormShift = 31 - NormShift;

	// Copy A and B into U and V respectively, shifting by NormShift. The
	// normalization allows the quotient estimation later to be more
	// accurate. We're using mutable buffers here instead of calling
	// `BigInt_SShift` for performance.
	bigint U = BigInt_SAllocate(A.WordCount + 1);
	bigint V = BigInt_SAllocate(B.WordCount);

	if (NormShift) {
		U.Words[0] = A.Words[0] << NormShift;
		for (usize I = 1; I < A.WordCount; I++)
			U.Words[I] = (A.Words[I] << NormShift)
					   | (A.Words[I - 1] >> (UHALF_BITS - NormShift));
		U.Words[A.WordCount] =
			A.Words[A.WordCount - 1] >> (UHALF_BITS - NormShift);

		V.Words[0] = B.Words[0] << NormShift;
		for (usize I = 1; I < B.WordCount; I++)
			V.Words[I] = (B.Words[I] << NormShift)
					   | (B.Words[I - 1] >> (UHALF_BITS - NormShift));
	} else {
		Mem_Cpy(U.Words, A.Words, A.WordCount * sizeof(uhalf));
		Mem_Cpy(V.Words, B.Words, B.WordCount * sizeof(uhalf));
		U.Words[A.WordCount] = 0;
	}

	// Perform long division
	for (usize I = 0; I <= A.WordCount - V.WordCount; I++) {
		usize DigitIndex = A.WordCount - I;

		// Estimate a quotient based on the biggest two digits of A and the
		// biggest of B. Refine the estimate by checking the next least
		// significant digits.
		usize UW   = ((usize) U.Words[DigitIndex] << UHALF_BITS)
				   | (usize) U.Words[DigitIndex - 1];
		usize VW   = (usize) V.Words[V.WordCount - 1];
		usize QHat = UW / VW;
		usize RHat = UW % VW;

		do {
			if (QHat < UHALF_MAX
				&& QHat * (usize) V.Words[V.WordCount - 2]
					   <= ((RHat << UHALF_BITS)
						   | (usize) U.Words[DigitIndex - 2]))
				break;
			QHat--;
			RHat += VW;
		} while (RHat < UHALF_MAX);

		// Multiply out QHat by V and subtract it from U
		ssize K = 0, T;
		for (usize J = 0; J < V.WordCount; J++) {
			usize P = QHat * V.Words[J];
			T		= U.Words[DigitIndex - V.WordCount + J]
					- K
					- (P & (usize) UHALF_MAX);
			U.Words[DigitIndex - V.WordCount + J] = T;
			K = (P >> UHALF_BITS) - (T >> UHALF_BITS);
		}
		T					= U.Words[DigitIndex] - K;
		U.Words[DigitIndex] = T;

		// If the remainder we subtracted was larger than the multiplied
		// quotient, decrement the quotient and remove the corresponding
		// remainder amount.
		if (T < 0) {
			QHat--;
			K = 0;
			for (usize J = 0; J < V.WordCount; J++) {
				T = U.Words[DigitIndex - V.WordCount + J] + V.Words[J] + K;
				U.Words[DigitIndex - V.WordCount + J] = T;
				K									  = T >> UHALF_BITS;
			}
			U.Words[DigitIndex] += K;
		}

		if (QuotOut) QuotOut->Words[DigitIndex - V.WordCount] = QHat;
	}

	if (RemOut) {
		// Shift the remainder (now U) into RemOut
		if (NormShift) {
			for (usize I = 0; I < V.WordCount - 1; I++)
				RemOut->Words[I] = (U.Words[I + 1] << (UHALF_BITS - NormShift))
								 | (U.Words[I] >> NormShift);
			RemOut->Words[V.WordCount - 1] =
				U.Words[V.WordCount - 1] >> NormShift;
		} else {
			Mem_Cpy(RemOut->Words, U.Words, sizeof(uhalf) * V.WordCount);
		}
	}

	Stack_Pop();
}

void
BigInt_SDivRem(bigint A, bigint B, bigint *QuotOut, bigint *RemOut)
{
	// TODO: Tests

	Stack_Push();
	bigint AP = A, BP = B;

	Assert(!BigInt_IsZero(B));
	if (BigInt_IsZero(A)) {
		if (QuotOut) *QuotOut = BigInt(0);
		if (RemOut) *RemOut = BigInt(0);
		return;
	}

	b08 IsNegative = FALSE;
	if (BigInt_IsNegative(AP)) {
		AP		   = BigInt_SNegate(AP);
		IsNegative = !IsNegative;
	}
	if (BigInt_IsNegative(BP)) {
		BP		   = BigInt_SNegate(BP);
		IsNegative = !IsNegative;
	}

	AP = BigInt_Flatten(AP);
	BP = BigInt_Flatten(BP);
	if (!AP.WordCount) AP.SWords = &A.Word, AP.WordCount = 1;
	if (!BP.WordCount) BP.SWords = &B.Word, BP.WordCount = 1;

	s08 Cmp = BigInt_Compare(AP, BP);
	if (BP.Words[BP.WordCount - 1] == 0) BP.WordCount--;

	bigint Quot = BigInt(0), Rem = BigInt(0);
	if (Cmp < 0) {
		Quot = BigInt(0);
		Rem	 = A;
	} else if (Cmp == 0) {
		Quot = BigInt(1);
		Rem	 = BigInt(0);
	} else if (BP.WordCount == 1 && BP.SWords[0] == 1) {
		Quot = A;
		Rem	 = BigInt(0);
	} else if (BP.WordCount >= 2) {
		BigInt_DivideUnsignedMultiWord(
			AP,
			BP,
			QuotOut ? &Quot : NULL,
			RemOut ? &Rem : NULL
		);
	} else if (AP.WordCount == 1) {
		Quot = BigInt(A.Word / B.Word);
		Rem	 = BigInt(A.Word % B.Word);
	} else {
		BigInt_DivideUnsignedSingleWord(
			AP,
			BP,
			QuotOut ? &Quot : NULL,
			RemOut ? &Rem : NULL
		);
	}

	if (IsNegative) {
		Quot = BigInt_SNegate(Quot);
		Rem	 = BigInt_SNegate(Rem);
	}

	Quot = BigInt_Flatten(Quot);
	Rem	 = BigInt_Flatten(Rem);

	Stack_Pop();

	if (QuotOut) {
		if (!Quot.WordCount) *QuotOut = Quot;
		else if (Quot.WordCount == 1) *QuotOut = BigInt(Quot.SWords[0]);
		else {
			*QuotOut	   = Quot;
			QuotOut->Words = Stack_Allocate(Quot.WordCount * sizeof(uhalf));
			Mem_Cpy(QuotOut->Words, Quot.Words, Quot.WordCount * sizeof(uhalf));
		}
	}

	if (RemOut) {
		if (!Rem.WordCount) *RemOut = Rem;
		else if (Rem.WordCount == 1) *RemOut = BigInt(Rem.SWords[0]);
		else {
			*RemOut		  = Rem;
			RemOut->Words = Stack_Allocate(Rem.WordCount * sizeof(uhalf));
			Mem_Cpy(RemOut->Words, Rem.Words, Rem.WordCount * sizeof(uhalf));
		}
	}
}

bigint
BigInt_SDiv(bigint A, bigint B)
{
	bigint Quot;
	BigInt_SDivRem(A, B, &Quot, NULL);
	return Quot;
}

bigint
BigInt_SRem(bigint A, bigint B)
{
	bigint Rem;
	BigInt_SDivRem(A, B, NULL, &Rem);
	return Rem;
}

s08
BigInt_Compare(bigint A, bigint B)
{
	Stack_Push();
	bigint Diff = BigInt_SSub(A, B);
	s08	   Cmp	= BigInt_IsNegative(Diff) ? -1 : BigInt_IsZero(Diff) ? 0 : 1;
	Stack_Pop();
	return Cmp;
}

ssize
BigInt_ToInt(bigint A)
{
	if (!A.WordCount) return A.Word;
	A = BigInt_Flatten(A);
	if (A.WordCount == 1) return A.SWords[0];
	Assert(A.WordCount == 2);
	return ((ssize) A.SWords[1] << SHALF_BITS) | (usize) A.Words[0];
}

void
BigInt_Print(bigint A)
{
	bigint AP = BigInt_Flatten(A);

	if (A.WordCount) {
		Printf("%#x", A.Words[A.WordCount - 1]);
		for (usize I = 1; I < A.WordCount; I++)
			Printf("_%.8x", A.Words[A.WordCount - I - 1]);
	} else {
		Printf("%#x", AP.Word);
	}
}
