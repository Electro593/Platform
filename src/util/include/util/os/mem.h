/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/**
 * @defgroup util_os_mem mem
 * @ingroup util_os
 * @brief Utilities for querying and allocating OS memory.
 *
 * @{
 */

#pragma once

#include <shared.h>
#include <util/alloc.h>

/**
 * @brief Returns the OS' virtual page size.
 * @return The page size, aligned to a power of two.
 */
pure api(util)
usize GetPageSize();

/**
 * @brief Returns an allocator which requests memory directly from the OS.
 *
 * Avoid making small allocations with this, as each allocation will be at least
 * PageSize regardless of requested size.
 *
 * @return The os allocator.
 */
pure api(util)
allocator GetOsAllocator();

/** @} */
