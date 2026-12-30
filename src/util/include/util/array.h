/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/**
 * @defgroup util_array array
 * @ingroup util
 * @brief Length-prefixed arrays and helpers.
 *
 * @{
 */

#pragma once

#include <shared.h>

/** A length-prefixed data view. */
typedef struct array {
	/** The number of bytes in the array. */
	usize Size;

	/** A pointer to the base of the array. */
	void * nullable Data;
} array;

/**
 * @brief Creates a new array with size and data
 *
 * @param Size The number of bytes in the array.
 * @param Data A pointer to the array's base.
 */
#define LArray(Size, Data) ((array) {(Size), (Data)})

/** A null array (0 size, nullptr data) */
#define nullarr LArray(0, nullptr)

/**
 * @brief Creates an empty array from a variable.
 *
 * @param Data The pointer to use as data.
 */
#define EArray(Data) LArray(0, (Data))

/**
 * @brief Creates an array from a variable.
 *
 * @param Data The pointer to use as data. Must not be void*.
 */
#define ArrayT(Data) LArray(sizeof(*(Data)), (Data))

/**
 * @brief Creates a slice of an array.
 *
 * @param Array The array to slice.
 * @param Offset The number of bytes from Array.Data to start, clamped to
 * Array.Size.
 * @param Size The number of bytes after Offset to span, clamped to Array's end.
 * @return The new array slice.
 */
nodiscard() api(util) array SliceArray(array Array, usize Offset, usize Size);

/**
 * @brief Fills an array's contents with the given byte.
 *
 * @param Dest The array to fill.
 * @param Byte The byte to fill with.
 * @return The filled array (Dest).
 */
array ArrayFill(array Dest, u08 Byte);

/**
 * @brief Clears an array's contents to zero.
 *
 * @param Dest The array to clear.
 * @return The cleared array (Dest).
 */
#define ArrayClear(Dest) ArrayFill(Dest, 0)

/**
 * @brief Copies one array's data into another.
 *
 * @param Dest The array to copy into.
 * @param Src The array to copy from.
 * @return The copied array (Dest).
 */
api(util) array ArrayCopy(array Dest, array Src);

/**
 * @brief Tests whether a pointer is within an array.
 *
 * @param Array The array to test against.
 * @param Data The pointer to check ownership of.
 * @return Whether Data is owned by Array.
 */
api(util) bool ArrayOwns(array Array, void *Data);

/**
 * @brief Tests whether an array is within another array.
 *
 * @param Parent The array to test ownership against.
 * @param Child The array which may or may not be within Parent.
 * @return Whether Child is fully contained within Parent.
 */
api(util) bool ArrayContains(array Parent, array Child);

/** @} */
