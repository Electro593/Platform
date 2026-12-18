/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <platform/shared.h>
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
	mutex_handle Mutex;

	heap_handle Handles[];
} heap;

typedef struct stack {
	mutex_handle Mutex;
	usize		 Size;
	u08			*Cursor;
	vptr		*FirstMarker;
} stack;

exported vptr		  Mem_Set(vptr Dest, s32 Data, usize Size);
exported vptr		  Mem_Cpy(vptr Dest, const void *Src, usize Size);
exported s08		  Mem_Cmp(vptr A, vptr B, usize Size);
exported usize		  Mem_BytesUntil(u08 *Data, u08 Byte);
exported heap		 *Heap_GetHeap(heap_handle *Handle);
exported heap_handle *Heap_GetHandleA(vptr Data);
exported heap		 *Heap_Init(vptr MemBase, u64 Size);
exported void		  Heap_Defragment(heap *Heap);
exported void Heap_AllocateBlock(heap *Heap, heap_handle *Handle, u32 Size);
exported void Heap_FreeBlock(heap *Heap, heap_handle *Handle);
exported heap_handle *_Heap_Allocate(heap *Heap, u32 Size, b08 Anchored);
exported heap_handle *Heap_Allocate(heap *Heap, u64 Size);
exported vptr		  Heap_AllocateA(heap *Heap, u64 Size);
exported void		  Heap_Resize(heap_handle *Handle, u32 NewSize);
exported void		  Heap_ResizeA(vptr *Data, u32 NewSize);
exported void		  Heap_Free(heap_handle *Handle);
exported void		  Heap_FreeA(vptr Data);
exported void		  Heap_Dump(heap *Heap);
exported stack		 *Stack_Init(vptr Mem, usize Size);
exported stack		 *Stack_Get(void);
exported void		  Stack_Set(stack *Stack);
exported void		  Stack_Push(void);
exported vptr		  Stack_GetCursor(void);
exported void		  Stack_SetCursor(vptr Cursor);
exported vptr		  Stack_Allocate(u64 Size);
exported void		  Stack_Pop(void);
