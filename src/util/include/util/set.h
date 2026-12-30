/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "memory.h"

#include <shared.h>

typedef struct array_list {
	vptr Data;
	u32	 ValueSize;
	u32	 Capacity;
	u32	 Count;
} array_list;

#define ARRAY_LIST(Type) array_list

#define ARRAY_LIST_FOREACH(...) _FOREACH(_ARRAY_LIST_FOREACH, 4, __VA_ARGS__)
#define _ARRAY_LIST_FOREACH(List, value, Value, I)                             \
	for (usize I = 0; (bool) (List) && I < (List)->Count; I = (List)->Count)   \
		for (                                                                  \
			value Value;                                                       \
			I < (List)->Count                                                  \
			&& (Value = *(const value *) ArrayList_At((array_list *) List, I), \
			   TRUE);                                                          \
			I++                                                                \
		)

#define ARRAY_LIST_FOREACH_PTR(...)                   \
	_FOREACH(_ARRAY_LIST_FOREACH_PTR, 4, __VA_ARGS__)
#define _ARRAY_LIST_FOREACH_PTR(List, value, Value, I)                         \
	for (usize I = 0; (bool) (List) && I < (List)->Count; I = (List)->Count)   \
		for (                                                                  \
			value * Value;                                                     \
			I < (List)->Count                                                  \
			&& (Value = (value *) ArrayList_At((array_list *) List, I), TRUE); \
			I++                                                                \
		)

typedef struct array_deque {
	vptr Data;
	u32	 ValueSize;
	u32	 Capacity;
	u32	 Count;
	u32	 Front;
} array_deque;

#define ARRAY_DEQUE_FOREACH(...) _FOREACH(_ARRAY_DEQUE_FOREACH, 4, __VA_ARGS__)
#define _ARRAY_DEQUE_FOREACH(Deque, value, Value, I)                          \
	for (u32 I = 0; (bool) (Deque) && I < (Deque)->Count; I = (Deque)->Count) \
		for (                                                                 \
			value Value;                                                      \
			I < (Deque)->Count                                                \
			&& (Value = *(value *) ArrayDeque_At(Deque, I), TRUE);            \
			I++                                                               \
		)

#define ARRAY_DEQUE_FOREACH_PTR(...)                   \
	_FOREACH(_ARRAY_DEQUE_FOREACH_PTR, 4, __VA_ARGS__)
#define _ARRAY_DEQUE_FOREACH_PTR(Deque, value, Value, I)                      \
	for (u32 I = 0; (bool) (Deque) && I < (Deque)->Count; I = (Deque)->Count) \
		for (                                                                 \
			value * Value;                                                    \
			I < (Deque)->Count                                                \
			&& (Value = (value *) ArrayDeque_At(Deque, I), TRUE);             \
			I++                                                               \
		)

typedef struct hashmap {
	heap_handle *Data;
	u32			 Capacity;
	u32			 EntryCount;
	u32			 EntrySize;
	u32			 KeySize;
	u32			 ValueSize;
	r32			 ResizeRate;
	r32			 ResizeThresh;

	vptr	 CmpParam;
	cmp_func Cmp;

	vptr	  HashParam;
	hash_func Hash;
} hashmap;

#define HASH_VACANT	 0
#define HASH_DELETED 1

#define HASHMAP_FOREACH_KEY(...) _FOREACH(_HASHMAP_FOREACH_KEY, 4, __VA_ARGS__)
#define _HASHMAP_FOREACH_KEY(Map, key, Key, I)                                \
	for (                                                                     \
		usize I = 0; (bool) (Map) && I < (Map)->Capacity; I = (Map)->Capacity \
	)                                                                         \
		for (                                                                 \
			key Key; I < (Map)->Capacity                                      \
					 && (Key = *(key *) ((Map)->Data->Data                    \
										 + (Map)->EntrySize * I               \
										 + sizeof(usize)),                    \
						true);                                                \
			I++                                                               \
		)                                                                     \
			if (*(usize *) ((Map)->Data->Data + (Map)->EntrySize * I) >= 2)

#define HASHMAP_FOREACH_VALUE(...)                   \
	_FOREACH(_HASHMAP_FOREACH_VALUE, 4, __VA_ARGS__)
#define _HASHMAP_FOREACH_VALUE(Map, value, Value, I)                          \
	for (                                                                     \
		usize I = 0; (bool) (Map) && I < (Map)->Capacity; I = (Map)->Capacity \
	)                                                                         \
		for (                                                                 \
			value Value; I < (Map)->Capacity                                  \
						 && (Value = *(value *) ((Map)->Data->Data            \
												 + (Map)->EntrySize * I       \
												 + sizeof(usize)              \
												 + (Map)->KeySize),           \
							true);                                            \
			I++                                                               \
		)                                                                     \
			if (*(usize *) ((Map)->Data->Data + (Map)->EntrySize * I) >= 2)

#define HASHMAP_FOREACH(I, Hash, key, Key, value, Value, Map)          \
	for (usize I = 0; (bool) (Map) && I < (Map)->Capacity; I++)        \
		for (                                                          \
			usize Hash =                                               \
				*(usize *) ((Map)->Data->Data + (Map)->EntrySize * I); \
			Hash >= 2;                                                 \
		)                                                              \
			for (                                                      \
				key Key = *(key *) ((Map)->Data->Data                  \
									+ (Map)->EntrySize * I             \
									+ sizeof(usize));                  \
				Hash;                                                  \
			)                                                          \
				for (                                                  \
					value Value = *(value *) ((Map)->Data->Data        \
											  + (Map)->EntrySize * I   \
											  + sizeof(usize)          \
											  + (Map)->KeySize);       \
					Hash;                                              \
					Hash = 0                                           \
				)

api(util) vptr BinarySearchArray(
	vptr	*Array,
	u32		 Start,
	u32		 End,
	vptr	 Target,
	type	 Type,
	cmp_func Func,
	vptr	 Param,
	u32		*IndexOut
);
api(util) void QuickSort(
	vptr  Data,
	usize ElementSize,
	usize ElementCount,
	s08 (*Cmp)(vptr A, vptr B)
);
api(util) array_list
ArrayList_Init(heap *Heap, u32 ValueSize, u32 InitialCapacity);
api(util) array_list ArrayList_Clone(const array_list *List);
api(util) void ArrayList_Reserve(array_list *List, u32 MinCapacity);
api(util) vptr ArrayList_At(array_list *List, u32 Index);
api(util) void ArrayList_Push(array_list *List, void *Value);
api(util) void ArrayList_Pop(array_list *List, vptr ValueOut);
api(util) void ArrayList_Reset(array_list *List);
api(util) void ArrayList_Free(array_list *List);
api(util) array_deque
ArrayDeque_Init(heap *Heap, u32 ValueSize, u32 InitialCapacity);
api(util) void ArrayDeque_Reserve(array_deque *Deque, u32 MinCapacity);
api(util) vptr ArrayDeque_At(array_deque *Deque, u32 Index);
api(util) vptr ArrayDeque_PeekFront(array_deque *Deque);
api(util) vptr ArrayDeque_PeekBack(array_deque *Deque);
api(util) vptr ArrayDeque_PushFront(array_deque *Deque, vptr Value);
api(util) vptr ArrayDeque_PushBack(array_deque *Deque, vptr Value);
api(util) void ArrayDeque_PopFront(array_deque *Deque, vptr ValueOut);
api(util) void ArrayDeque_PopBack(array_deque *Deque, vptr ValueOut);
api(util) void ArrayDeque_Free(array_deque *Deque);
api(util) hashmap HashMap_InitCustom(
	heap	 *Heap,
	u32		  KeySize,
	u32		  ValueSize,
	u32		  InitialCapacity,
	r32		  ResizeThresh,
	r32		  ResizeRate,
	hash_func HashFunc,
	vptr	  HashParam,
	cmp_func  CmpFunc,
	vptr	  CmpParam
);
api(util) hashmap
HashMap_InitStr(heap *Heap, u32 ValueSize, u32 InitialCapacity);
api(util) hashmap HashMap_Init(heap *Heap, u32 KeySize, u32 ValueSize);
api(util) vptr HashMap_GetRef(hashmap *Map, vptr Key);
api(util) b08 HashMap_Get(hashmap *Map, vptr Key, vptr ValueOut);
api(util) bool HashMap_Set(
	hashmap *Map,
	void	*Key,
	void	*Value,
	void	*StoredKeyOut,
	void	*PrevValueOut
);
api(util) b08
HashMap_Remove(hashmap *Map, vptr Key, vptr KeyOut, vptr ValueOut);
api(util) vptr HashMap_Add(hashmap *Map, vptr Key, vptr Value);
api(util) void HashMap_Free(hashmap *Map);
