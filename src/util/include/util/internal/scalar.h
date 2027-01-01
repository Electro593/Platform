/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

// IWYU pragma: private, include <util/scalar.h>
#pragma once

#include <shared.h>
#include <util/basic.h>
#include <util/intrin.h>

#define SCALAR_SIGNED_(N, Def)    \
	Def(N, Shh, signed char)      \
	Def(N, Sh, signed short)      \
	Def(N, S, signed int)         \
	Def(N, Sl, signed long)       \
	Def(N, Sll, signed long long)

#define SCALAR_UNSIGNED_(N, Def)    \
	Def(N, Uhh, unsigned char)      \
	Def(N, Uh, unsigned short)      \
	Def(N, U, unsigned int)         \
	Def(N, Ul, unsigned long)       \
	Def(N, Ull, unsigned long long)

#define SCALAR_REAL_(N, Def) \
	Def(N, F, float)         \
	Def(N, D, double)

#define SCALAR_INTEGER_(N, Def) SCALAR_SIGNED_(N, Def) SCALAR_UNSIGNED_(N, Def)
#define SCALAR_ALL_(N, Def)		SCALAR_INTEGER_(N, Def) SCALAR_REAL_(N, Def)

#define SCALAR_DEFINE_(N, P, T)		   MAC_CAT2(SCALAR_DEFINE_, N)(P, T)
#define SCALAR_GENERIC_ENTRY_(N, P, T) , T : P##N

#define SCALAR_GENERIC_1_(T, N, _0)               \
	generic((_0) T(N, SCALAR_GENERIC_ENTRY_))(_0)
#define SCALAR_GENERIC_2_(T, N, _0, _1)                        \
	generic(((_0) + (_1)) T(N, SCALAR_GENERIC_ENTRY_))(_0, _1)

#define SCALAR_DEFINE_MIN(P, T)                                  \
	static inline T P##Min(T A, T B) { return (A < B) ? A : B; }

#define SCALAR_DEFINE_MAX(P, T)                                  \
	static inline T P##Max(T A, T B) { return (A < B) ? B : A; }

#define SCALAR_DEFINE_LOG2(P, T)            \
	static inline u08 P##Log2(T Value)      \
	{                                       \
		Assert(Value > 0);                  \
		return IntrinBitScanReverse(Value); \
	}

#define SCALAR_DEFINE_RAISE_TO_POW2(P, T)   \
	static inline T P##RaiseToPow2(T Value) \
	{                                       \
		if (Value <= 1) return 1;           \
		Value = P##Log2(Value - 1) + 1;     \
		return (T) 1 << Value;              \
	}

#define SCALAR_OPS_(Def)                                             \
	SCALAR_ALL_(MIN, Def)                                            \
	SCALAR_ALL_(MAX, Def)                                            \
	SCALAR_UNSIGNED_(LOG2, Def) SCALAR_UNSIGNED_(RAISE_TO_POW2, Def)

SCALAR_OPS_(SCALAR_DEFINE_)
