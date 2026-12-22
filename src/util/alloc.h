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

typedef struct bump_alloc_block {
	struct bump_alloc_block * nullable Prev;

	usize Size;
	usize Capacity;
} bump_alloc_block;

typedef struct bump_alloc {
	bump_alloc_block * nonnull Last;

	usize DefaultAlign;
} bump_alloc;

typedef struct block_alloc {
	usize DefaultAlign;
} block_alloc;
