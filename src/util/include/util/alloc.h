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

typedef enum alloc_op : u16 {
	ALLOC_NEW	  = 0x0001,
	ALLOC_RESIZE  = 0x0002,
	ALLOC_FREE	  = 0x0004,
	ALLOC_OWNS	  = 0x0008,
	ALLOC_PUSH	  = 0x0010,
	ALLOC_POP	  = 0x0020,
	ALLOC_RESET	  = 0x0040,
	ALLOC_DESTROY = 0x0080,
	ALLOC_CAPS	  = 0x0100
} alloc_op;

typedef struct alloc_caps {
	bool	 Multithreaded;
	u08		 MinAlignExp;
	alloc_op SupportedOps;
} alloc_caps;

typedef struct allocator {
	void * nullable Data;
	bool (*Proc)(
		void * nullable restrict AllocData,
		alloc_op Op,
		void * nullable restrict * nullable restrict Data,
		usize Size,
		usize Align
	);
} allocator;

void * nullable Alloc(usize Size);
void * nullable AllocAligned(usize Size, usize Align);
void Realloc(void * nullable restrict * nonnull restrict Data, usize Size);
void ReallocAligned(
	void * nullable restrict * nonnull restrict Data,
	usize Size,
	usize Align
);
void Free(void * nullable restrict * nonnull restrict Data);

void * nullable AllocTemp(usize Size);
void * nullable AllocTempAligned(usize Size, usize Align);
void ResetTemp();

// TODO: Macro frame cleanup
void TempFrame();
