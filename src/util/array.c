/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <shared.h>
#include <util/array.h>
#include <util/basic.h>
#include <util/intrin.h>

array
SliceArray(array Array, usize Offset, usize Size)
{
	if (!Array.Data) return nullarr;
	if (Offset > Array.Size) Offset = Array.Size;
	if (Size > Array.Size - Offset) Size = Array.Size - Offset;
	return LArray(Size, (void *) ((usize) Array.Data + Offset));
}

array
ArrayFill(array Dest, u08 Byte)
{
	MemSet(AssertNonnull(Dest.Data), Byte, Dest.Size);
	return Dest;
}

array
ArrayCopy(array Dest, array Src)
{
	usize Size = MIN(Dest.Size, Src.Size);
	if (Size)
		MemMove(AssertNonnull(Dest.Data), AssertNonnullConst(Src.Data), Size);
	return Dest;
}

bool
ArrayOwns(array Array, void *Data)
{
	return (usize) Array.Data <= (usize) Data
		&& (usize) Data < (usize) Array.Data + Array.Size;
}

bool
ArrayContains(array Parent, array Child)
{
	return (usize) Parent.Data <= (usize) Child.Data
		&& (usize) Child.Data + Child.Size <= (usize) Parent.Data + Parent.Size;
}
