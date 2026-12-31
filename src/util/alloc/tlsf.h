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

#ifndef TLSF_CONFIG
	#define TLSF_SLI	   5
	#define TLSF_ALIGN_EXP 4
	#define TLSF_LIMIT_EXP 48
#endif

static_assert(TLSF_ALIGN_EXP > 2);
static_assert(TLSF_ALIGN_EXP < TLSF_LIMIT_EXP);
static_assert(TLSF_LIMIT_EXP + TLSF_SLI < SIZE_BITS);

#define TLSF_FL_LEN (TLSF_LIMIT_EXP - TLSF_ALIGN_EXP)
#define TLSF_SL_LEN ((usize) 1 << (TLSF_SLI + TLSF_ALIGN_EXP))

#define TLSF_META_FREE 1
#define TLSF_META_LAST 2
#define TLSF_META_SIZE (USIZE_MAX << SIZE_EXP)

typedef struct tlsf_block_header tlsf_block_header;
typedef struct tlsf_free_block	 tlsf_free_block;
typedef struct tlsf_pool		 tlsf_pool;
typedef struct tlsf_alloc		 tlsf_alloc;

struct tlsf_block_header {
	usize Meta;

	tlsf_block_header * nullable PrevPhys;
};

struct tlsf_free_block {
	tlsf_block_header Header;

	tlsf_free_block * nullable Next;
	tlsf_free_block * nullable Prev;
};

struct tlsf_pool {
	tlsf_block_header Sentinel;

	tlsf_pool * nullable Next;

	array Data;
};

struct tlsf_alloc {
	tlsf_pool Pool;

	allocator Backing;
	usize	  DefaultAlign;

	usize FlBitmap;
	usize SlBitmaps[TLSF_FL_LEN];

	tlsf_block_header * nullable SlBlocks[TLSF_FL_LEN][TLSF_SL_LEN];
};
