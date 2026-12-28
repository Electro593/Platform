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

#ifdef _DEBUG
typedef struct bump_alloc_frame {
	struct bump_alloc_frame * nullable Prev;

	usize Used;
	usize Allocations;
} bump_alloc_frame;
#else
typedef struct bump_alloc_frame bump_alloc_frame;
#endif

/** A single contiguous memory block in a bump allocator. */
typedef struct bump_alloc_block {
	/** The previous block in the stack. */
	struct bump_alloc_block * nullable Prev;

	/** The base address of the block. */
	void * nonnull Data;

	/** The block's allocated size. */
	usize Size;

	/** The block's reserved size, minus metadata. */
	usize Capacity;

#ifdef _DEBUG
	bump_alloc_frame * nonnull LastFrame;
#endif
} bump_alloc_block;

/** A bump allocator's metadata. */
typedef struct bump_alloc {
	/** The bottommost block in the stack. */
	bump_alloc_block FirstBlock;

	/** The topmost block in the stack. */
	bump_alloc_block * nonnull Last;

	/** Default alignment when not otherwise specified. */
	usize DefaultAlign;

#ifdef _DEBUG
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
