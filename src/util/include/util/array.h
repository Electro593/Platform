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

/** A length-prefixed data view. */
typedef struct array {
	/** The number of bytes in the array. */
	usize Size;

	/** A pointer to the base of the array. */
	void * nullable Data;
} array;

/** A null array (0 size, nullptr data) */
#define nullarr ((array) {})

/**
 * @brief Create a slice of an array.
 *
 * @param Array The array to sliec.
 * @param Offset The number of bytes from Array.Data to start, clamped to
 * Array.Size.
 * @param Size The number of bytes after Offset to span, clamped to Array's end.
 * @return The new array slice.
 */
array SliceArray(array Array, usize Offset, usize Size);

/**
 * @brief Copy one array's data into another.
 *
 * @param Dest The array to copy into.
 * @param Src The array to copy from.
 */
void CopyArray(array Dest, array Src);
