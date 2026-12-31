/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/**
 * @ingroup util_alloc
 *
 * @{
 */

#pragma once

#include <shared.h>
#include <util/alloc.h>
#include <util/array.h>

/** Metadata for FixedAllocator. */
typedef struct fixed_alloc {
	/** The fixed-size backing to allocate from. */
	array Backing;

	/** A cursor pointer into Backing. */
	usize Used;
} fixed_alloc;

/**
 * @brief Creates a fixed-size allocator from an array.
 *
 * This allocator is extremely minimal, only supporting a bump-style AllocNew()
 * until it runs out of capacity. This is useful to pass into a composable
 * allocator, to allow it to be backed by a fixed-size array.
 *
 * @param Array The array to use as backing.
 * @param[out] Metadata The allocator's metadata. If null, the metadata will be
 * stored at the top of Array. Must outlive the returned allocator.
 * @result The new allocator.
 */
api(util) allocator
CreateFixedAllocator(array Array, fixed_alloc * nullable Metadata);

/** @} */
