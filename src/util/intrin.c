/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <shared.h>
#include <util/intrin.h>

[[clang::no_builtin("memset")]] used static void * nonnull
memset(void * nonnull Dest, s32 Byte, usize Size)
{
	for (usize I = 0; I < Size; I++) ((u08 *) Dest)[I] = Byte;
	return Dest;
}

[[clang::no_builtin("memcpy")]] used static void * nonnull
memcpy(void * nonnull Dest, const void * nonnull Src, usize Size)
{
	for (usize I = 0; I < Size; I++) ((u08 *) Dest)[I] = ((u08 *) Src)[I];
	return Dest;
}

[[clang::no_builtin("memmove")]] used static void * nonnull
memmove(void * nonnull Dest, const void * nonnull Src, usize Size)
{
	if ((usize) Src <= (usize) Dest || (usize) Dest + Size <= (usize) Src)
		return memcpy(Dest, Src, Size);
	for (usize I = Size; I > 0; I--)
		((u08 *) Dest)[I - 1] = ((u08 *) Src)[I - 1];
	return Dest;
}

[[clang::no_builtin("memcmp")]] used static s32
memcmp(const void * nonnull A, const void * nonnull B, usize Size)
{
#if IS_64BIT
	typedef v16u8 vec;
#else
	typedef usize vec;
#endif

	usize I = 0;
	for (; I / sizeof(vec) < Size / sizeof(vec); I += sizeof(vec)) {
		usize J = I / sizeof(vec);
		if (__builtin_reduce_or(((vec *) A)[J] ^ ((vec *) B)[J])) break;
	}
	for (; I < Size; I++) {
		s32 Delta = (s32) ((u08 *) A)[I] - (s32) ((u08 *) B)[I];
		if (Delta) return Delta;
	}
	return 0;
}
