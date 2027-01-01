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

#pragma clang assume_nonnull begin

#ifndef TLSF_CONFIG
	#define TLSF_SLI_EXP   5
	#define TLSF_LIMIT_EXP 48
#endif

#define TLSF_MBS_EXP   (SIZE_EXP + 2)
#define TLSF_ALIGN_EXP (SIZE_EXP + 1)

#define TLSF_FLI   (TLSF_LIMIT_EXP - TLSF_ALIGN_EXP)
#define TLSF_SLI   ((usize) 1 << TLSF_SLI_EXP)
#define TLSF_MBS   ((usize) 1 << TLSF_MBS_EXP)
#define TLSF_ALIGN (2 * alignof(void *))

#define TLSF_META_FREE ((usize) 1)
#define TLSF_META_POOL ((usize) 2)
#define TLSF_META_SIZE (USIZE_MAX << 2)

typedef struct tlsf_block_header tlsf_block_header;
typedef struct tlsf_free_block	 tlsf_free_block;
typedef struct tlsf_pool		 tlsf_pool;
typedef struct tlsf_alloc		 tlsf_alloc;

struct tlsf_block_header {
	usize Meta;
};

struct tlsf_free_block {
	tlsf_block_header * nullable PrevPhys;
	
	tlsf_block_header Header;
	
	tlsf_free_block * nullable Next;
	tlsf_free_block * nullable Prev;
};

static_assert(TLSF_MBS_EXP < TLSF_LIMIT_EXP);
static_assert(TLSF_FLI < SIZE_BITS);
static_assert(TLSF_SLI < SIZE_BITS);
static_assert(TLSF_ALIGN == (usize) 1 << TLSF_ALIGN_EXP);

struct tlsf_pool {
	tlsf_block_header Sentinel;

	tlsf_pool * nullable Next;
};

struct tlsf_alloc {
	tlsf_pool Pool;

	allocator Backing;
	usize	  PoolCapacity;

	usize FlBitmap;
	usize SlBitmaps[TLSF_FLI];

	tlsf_free_block * nullable Blocks[TLSF_FLI][TLSF_SLI];
};

#pragma clang assume_nonnull end
