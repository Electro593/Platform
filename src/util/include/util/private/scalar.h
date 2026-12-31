/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

// IWYU pragma: private
#pragma once

#include <shared.h>

#define SCALAR_DECLARE_U_LOG2(P, T) api(util) T P##Log2(T Value);
#define SCALAR_DECLARE_U_RAISE_TO_POW2(P, T) \
	api(util) T P##RaiseToPow2(T Value);

#define SCALAR_SIGNED(N, Def)     \
	Def(N, Shh, signed char)      \
	Def(N, Sh, signed short)      \
	Def(N, S, signed int)         \
	Def(N, Sl, signed long)       \
	Def(N, Sll, signed long long)

#define SCALAR_UNSIGNED(N, Def)     \
	Def(N, Uhh, unsigned char)      \
	Def(N, Uh, unsigned short)      \
	Def(N, U, unsigned int)         \
	Def(N, Ul, unsigned long)       \
	Def(N, Ull, unsigned long long)

#define SCALAR_OPS(Def)                                                \
	SCALAR_UNSIGNED(U_LOG2, Def) SCALAR_UNSIGNED(U_RAISE_TO_POW2, Def)

#define SCALAR_DECLARE(N, P, T) MAC_CAT2(SCALAR_DECLARE_, N)(P, T)
#define SCALAR_DEFINE(N, P, T)	MAC_CAT2(SCALAR_DEFINE_, N)(P, T)

SCALAR_OPS(SCALAR_DECLARE)

#define SCALAR_GENERIC_ENTRY(N, P, T) , T : P##N

#define SCALAR_GENERIC_U1(N, V)                              \
	generic((V) SCALAR_UNSIGNED(N, SCALAR_GENERIC_ENTRY))(V)
