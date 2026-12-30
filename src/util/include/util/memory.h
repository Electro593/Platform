/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <os.h>
#include <shared.h>

#define ALLOC_ALIGN_EXP (SIZE_ALIGN_EXP + 1)

#define HEAP(Type) heap_handle *

typedef struct heap_handle {
	vptr Data;
	u64	 Index	  : 16;
	u64	 Offset	  : 46;
	u64	 Free	  : 1;
	u64	 Anchored : 1;
	u32	 Size;
	u16	 PrevFree;
	u16	 NextFree;
	u16	 PrevUsed;
	u16	 NextUsed;
	u16	 PrevBlock;
	u16	 NextBlock;
} heap_handle;

typedef struct {
	os_mutex_handle Mutex;

	heap_handle Handles[];
} heap;

typedef struct stack {
	os_mutex_handle Mutex;
	usize			Size;
	u08			   *Cursor;
	vptr		   *FirstMarker;
} stack;

api(util) vptr Mem_Set(vptr Dest, s32 Data, usize Size);
api(util) vptr Mem_Cpy(vptr Dest, const void *Src, usize Size);
api(util) s08 Mem_Cmp(vptr A, vptr B, usize Size);
api(util) usize Mem_BytesUntil(u08 *Data, u08 Byte);
api(util) heap *Heap_GetHeap(heap_handle *Handle);
api(util) heap_handle *Heap_GetHandleA(vptr Data);
api(util) heap *Heap_Init(vptr MemBase, u64 Size);
api(util) void Heap_Defragment(heap *Heap);
api(util) void Heap_AllocateBlock(heap *Heap, heap_handle *Handle, u32 Size);
api(util) void Heap_FreeBlock(heap *Heap, heap_handle *Handle);
api(util) heap_handle *_Heap_Allocate(heap *Heap, u32 Size, b08 Anchored);
api(util) heap_handle *Heap_Allocate(heap *Heap, u64 Size);
api(util) vptr Heap_AllocateA(heap *Heap, u64 Size);
api(util) void Heap_Resize(heap_handle *Handle, u32 NewSize);
api(util) void Heap_ResizeA(vptr *Data, u32 NewSize);
api(util) void Heap_Free(heap_handle *Handle);
api(util) void Heap_FreeA(vptr Data);
api(util) void Heap_Dump(heap *Heap);
api(util) stack *Stack_Init(vptr Mem, usize Size);
api(util) stack *Stack_Get(void);
api(util) void Stack_Set(stack *Stack);
api(util) void Stack_Push(void);
api(util) vptr Stack_GetCursor(void);
api(util) void Stack_SetCursor(vptr Cursor);
api(util) vptr Stack_Allocate(u64 Size);
api(util) void Stack_Pop(void);
