/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <shared.h>
#include <util/alloc.h>
#include <util/array.h>

typedef struct bump_alloc_frame bump_alloc_frame;
typedef struct bump_alloc_block bump_alloc_block;

#ifdef _DEBUG
	#define INCLUDE_STATS 1
#else
	#define INCLUDE_STATS 0
#endif

struct bump_alloc_frame {
#if INCLUDE_STATS
	bump_alloc_frame * nullable Prev;

	usize Used;
	usize Allocations;
#else
	bool Unused_;
#endif
};

/** A single contiguous memory block in a bump allocator. */
struct bump_alloc_block {
	/** The previous block in the stack. */
	bump_alloc_block * nullable Prev;

	/** The base address of the block. */
	void * nonnull Data;

	/** The block's allocated size. */
	usize Size;

	/** The block's reserved size, minus metadata. */
	usize Capacity;

#if INCLUDE_STATS
	bump_alloc_frame * nonnull LastFrame;
#endif
};

/** A bump allocator's metadata. */
typedef struct bump_alloc {
	/** The backing memory source. */
	allocator Backing;

	/** The bottommost block in the stack. */
	bump_alloc_block FirstBlock;

	/** The topmost block in the stack. */
	bump_alloc_block * nonnull Last;

	/** Default alignment when not otherwise specified. */
	usize DefaultAlign;

#if INCLUDE_STATS
	bump_alloc_frame FirstFrame;

	usize Reserved;
	usize TotalAllocations;
	usize TotalFrames;
#endif
} bump_alloc;

array BumpAllocProc(
	void * nullable AllocData,
	alloc_op		Op,
	array			Data,
	usize			Size,
	usize			Align
);
