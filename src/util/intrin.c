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

[[clang::no_builtin("memset")]] void * nonnull
memset(void * nonnull Dest, s32 Byte, usize Size)
{
	for (usize I = 0; I < Size; I++) ((u08 *) Dest)[I] = Byte;
	return Dest;
}

[[clang::no_builtin("memcpy")]] void * nonnull
memcpy(void * nonnull Dest, const void * nonnull Src, usize Size)
{
	for (usize I = 0; I < Size; I++) ((u08 *) Dest)[I] = ((u08 *) Src)[I];
	return Dest;
}

[[clang::no_builtin("memmove")]] void * nonnull
memmove(void * nonnull Dest, const void * nonnull Src, usize Size)
{
	if ((usize) Dest <= (usize) Src || (usize) Src + Size <= (usize) Dest)
		return memcpy(Dest, Src, Size);
	for (usize I = Size; I > 0; I--)
		((u08 *) Dest)[I - 1] = ((u08 *) Src)[I - 1];
	return Dest;
}

[[clang::no_builtin("memcmp")]] s32
memcmp(const void * nonnull A, const void * nonnull B, usize Size)
{
	usize I = 0;
	for (; I / sizeof(vu16u8) < Size / sizeof(vu16u8); I += sizeof(vu16u8)) {
		usize J = I / sizeof(vu16u8);
		if (__builtin_reduce_or(((vu16u8 *) A)[J] ^ ((vu16u8 *) B)[J])) break;
	}
	for (; I < Size; I++) {
		s32 Delta = (s32) ((u08 *) A)[I] - (s32) ((u08 *) B)[I];
		if (Delta) return Delta;
	}
	return 0;
}
