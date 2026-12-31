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
#include <util/internal/scalar.h>

#define S08_MIN ((s08) 0x80ll)
#define U08_MIN ((u08) 0x00ull)
#define S08_MAX ((s08) 0x7Fll)
#define U08_MAX ((u08) 0xFFull)

#define S16_MIN ((s16) (-0x7FFF - 1))
#define S16_MAX ((s16) 0x7FFF)
#define U16_MIN ((u16) 0)
#define U16_MAX ((u16) 0xFFFF)

#define S32_MIN ((s32) (-0x7FFFFFFF - 1))
#define S32_MAX ((s32) 0x7FFFFFFF)
#define U32_MIN ((u32) 0)
#define U32_MAX ((u32) 0xFFFFFFFF)

#if IS_64BIT
	#define S64_MIN ((s64) 0x8000000000000000ll)
	#define U64_MIN ((u64) 0x0000000000000000ull)
	#define S64_MAX ((s64) 0x7FFFFFFFFFFFFFFFll)
	#define U64_MAX ((u64) 0xFFFFFFFFFFFFFFFFull)

	#define SHALF_BITS 32
	#define UHALF_BITS 32
	#define SHALF_MIN  S32_MIN
	#define UHALF_MIN  U32_MIN
	#define SHALF_MAX  S32_MAX
	#define UHALF_MAX  U32_MAX

	#define SSIZE_BITS 64
	#define USIZE_BITS 64
	#define SSIZE_MIN  S64_MIN
	#define USIZE_MIN  U64_MIN
	#define SSIZE_MAX  S64_MAX
	#define USIZE_MAX  U64_MAX
#else
	#define SHALF_BITS 16
	#define UHALF_BITS 16
	#define SHALF_MIN  S16_MIN
	#define UHALF_MIN  U16_MIN
	#define SHALF_MAX  S16_MAX
	#define UHALF_MAX  U16_MAX

	#define SSIZE_BITS 32
	#define USIZE_BITS 32
	#define SSIZE_MIN  S32_MIN
	#define USIZE_MIN  U32_MIN
	#define SSIZE_MAX  S32_MAX
	#define USIZE_MAX  U32_MAX
#endif

// TODO: Stop relying on UB
#define R32_SIGN_MASK	   0x80000000
#define R32_EXPONENT_MASK  0x7F800000
#define R32_MANTISSA_MASK  0x007FFFFF
#define R32_MANTISSA_BITS  23
#define R32_SIGN_SHIFT	   31
#define R32_EXPONENT_SHIFT 23
#define R32_EXPONENT_BIAS  127
#define R32_MAX			   FORCE_CAST(u32, 0x7F7FFFFF, r32)
#define R32_NAN(Payload)                                                    \
	FORCE_CAST(u32, R32_EXPONENT_MASK | (Payload & R32_MANTISSA_MASK), r32)
#define R32_NNAN(Payload)                                                  \
	FORCE_CAST(                                                            \
		u32,                                                               \
		R32_SIGN_MASK | R32_EXPONENT_MASK | (Payload & R32_MANTISSA_MASK), \
		r32                                                                \
	)
#define R32_INF	 R32_NAN(0)
#define R32_NINF R32_NNAN(0)
#define R32_PI	 3.14159265359f

#define R64_SIGN_MASK	   0x8000000000000000
#define R64_EXPONENT_MASK  0x7FF0000000000000
#define R64_MANTISSA_MASK  0x000FFFFFFFFFFFFF
#define R64_QUIET_MASK	   0x0008000000000000
#define R64_EXPONENT_BITS  11
#define R64_MANTISSA_BITS  52
#define R64_SIGN_SHIFT	   63
#define R64_EXPONENT_SHIFT 52
#define R64_EXPONENT_BIAS  1023
#define R64_EXPONENT_MAX                                            \
	((R64_EXPONENT_MASK >> R64_EXPONENT_SHIFT) - R64_EXPONENT_BIAS)
#define R64_EXPONENT_MIN (0 - R64_EXPONENT_BIAS)
#define R64_CREATE(SIGN, EXPONENT, MANTISSA)                                  \
	FORCE_CAST(                                                               \
		u64,                                                                  \
		(((u64) (SIGN) << R64_SIGN_SHIFT) & R64_SIGN_MASK)                    \
			| (((u64) ((EXPONENT) + R64_EXPONENT_BIAS) << R64_EXPONENT_SHIFT) \
			   & R64_EXPONENT_MASK)                                           \
			| ((u64) (MANTISSA) & R64_MANTISSA_MASK),                         \
		r64                                                                   \
	)
#define R64_NAN(PAYLOAD)  R64_CREATE(0, R64_EXPONENT_MAX, PAYLOAD)
#define R64_NNAN(PAYLOAD) R64_CREATE(1, R64_EXPONENT_MAX, PAYLOAD)
#define R64_INF			  R64_NAN(0)
#define R64_NINF		  R64_NNAN(0)

#define RAND_POLYNOMIAL_MASK32 0xB4BCD35C
#define RAND_POLYNOMIAL_MASK31 0x7A5BC2E3

typedef struct r64_bits {
	r64 R64;
	u64 U64;
} r64_bits;

typedef struct random {
	u32 LFSR32;
	u32 LFSR31;
} random;

api(util) r32 R32_Floor(r32 N);
api(util) r32 R32_Ceil(r32 N);
api(util) r32 R32_Abs(r32 N);
api(util) r32 R32_Sign(r32 N);
api(util) r32 R32_Round(r32 N);
api(util) s32 R32_Exponent(r32 N);
api(util) r32 R32_Max(r32 A, r32 B);
api(util) r32 R32_Min(r32 A, r32 B);
api(util) r32 R32_Median(r32 A, r32 B, r32 C);
api(util) r32 R32_Lerp(r32 S, r32 E, r32 t);
api(util) r32 R32_Remainder(r32 Dividend, r32 Divisor);
api(util) b08 R32_Within(r32 Num, r32 Start, r32 End, r32 Epsilon);
api(util) r32 R32_Clamp(r32 N, r32 S, r32 E);
api(util) r32 R32_sqrt(r32 N);
api(util) r32 R32_cbrt(r32 N);
api(util) r32 R32_sin(r32 R);
api(util) r32 R32_cos(r32 R);
api(util) r32 R32_tan(r32 R);
api(util) r32 R32_arccos(r32 N);
api(util) u32 R32_SolveLinear(r32 C1, r32 C0, r32 *Roots);
api(util) u32 R32_SolveQuadratic(r32 C2, r32 C1, r32 C0, r32 *Roots);
api(util) u32 R32_SolveCubic(r32 C3, r32 C2, r32 C1, r32 C0, r32 *Roots);
api(util) s32 S32_Sign(s32 N);
api(util) s32 S32_Abs(s32 N);
api(util) s32 S32_Clamp(s32 N, s32 S, s32 E);
api(util) u08 U08_Max(u08 A, u08 B);
api(util) u08 U08_Min(u08 A, u08 B);
api(util) u08 U08_Median(u08 A, u08 B, u08 C);
api(util) u08 U08_Lerp(u08 A, u08 B, r32 T);
api(util) u32 U32_Abs(u32 N);
api(util) u32 U32_Min(u32 A, u32 B);
api(util) u32 U32_Max(u32 A, u32 B);
api(util) u32 U32_RoundUpPow2(u32 N);
api(util) random Rand_Init(u32 Seed);
api(util) u32 Rand_Next(random *Random);
api(util) s32 S32_RandRange(random *Random, s32 Min, s32 Max);
api(util) r32 R32_Random(random *Random);
api(util) r32 R32_RandRange(random *Random, r32 Min, r32 Max);

#define Log2(Value)		   SCALAR_GENERIC_U1(Log2, Value)
#define RaiseToPow2(Value) SCALAR_GENERIC_U1(RaiseToPow2, Value)
