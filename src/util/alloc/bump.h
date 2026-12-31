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

struct bump_alloc_block {
	bump_alloc_block * nullable Prev;

	void * nonnull Data;

	usize Used;
	usize Capacity;

#if INCLUDE_STATS
	bump_alloc_frame * nonnull LastFrame;
#endif
};

typedef struct bump_alloc {
	allocator Backing;

	bump_alloc_block		   FirstBlock;
	bump_alloc_block * nonnull Last;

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
