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

/**
 * @brief Creates a new TLSF allocator.
 *
 * Based on the paper at
 * http://www.gii.upv.es/tlsf/files/papers/ecrts04_tlsf.pdf by Masmano et al.
 *
 * @param Backing The backing allocator to request new blocks from.
 * @param InitialCapacity The base capacity of the allocator. Additional
 * capacity will be requested as needed.
 * @param DefaultAlign The default allocation alignment when not explicitly
 * specified. If 0, it will default to 2 times the operating system's data word
 * alignment.
 * @return The new allocator.
 */
api(util) allocator CreateTlsfAllocator(
	allocator Backing,
	usize	  InitialCapacity,
	usize	  DefaultAlign
);

/** @} */
