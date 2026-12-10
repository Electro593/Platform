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

#ifndef INCLUDE_HEADER
#define INCLUDE_HEADER
#define _DEFINED_INCLUDE_HEADER
#endif

#include "intrin.c"

#ifdef _DEFINED_INCLUDE_HEADER
#undef INCLUDE_HEADER
#undef _DEFINED_INCLUDE_HEADER
#endif

typedef enum atomic_fence {
	ATOMIC_FENCE_NONE	 = 0,
	ATOMIC_FENCE_CONSUME = 1,
	ATOMIC_FENCE_FETCH	 = 2,
	ATOMIC_FENCE_STORE	 = 3,
	ATOMIC_FENCE_FULL	 = 4,
	ATOMIC_FENCE_GLOBAL	 = 5,
} atomic_fence;

#define _ATOMIC_POINTER(Pointer)                                        \
	_Generic((Pointer), atomic(typeof_unqual(*(Pointer))) *: (Pointer))

#define _ATOMIC_CONST_POINTER(Pointer)                       \
	_Generic(                                                \
		(Pointer),                                           \
		atomic(typeof_unqual(*(Pointer))) *: (Pointer),      \
		const atomic(typeof_unqual(*(Pointer))) *: (Pointer) \
	)

#define _ATOMIC_FENCE_PARAM(Default, ...)       \
	MAC_HEAD(__VA_OPT__(__VA_ARGS__, ) Default)
#define _ATOMIC_FENCE_PARAM2(Default, ...)                         \
	MAC_HEAD(MAC_REST(__VA_OPT__(__VA_ARGS__, ) Default, Default))

#if defined(__clang__)
#define _ATOMIC_COMPILER_FENCE			__c11_atomic_signal_fence
#define _ATOMIC_FENCE					__c11_atomic_thread_fence
#define _ATOMIC_FETCH					__c11_atomic_load
#define _ATOMIC_STORE					__c11_atomic_store
#define _ATOMIC_EXCHANGE				__c11_atomic_exchange
#define _ATOMIC_COMPARE_EXCHANGE		__c11_atomic_compare_exchange_weak
#define _ATOMIC_COMPARE_EXCHANGE_STRONG __c11_atomic_compare_exchange_strong
#define _ATOMIC_FETCH_AND				__c11_atomic_fetch_and
#define _ATOMIC_AND_FETCH(V, A, F) (__c11_atomic_fetch_and((V), (A), (F)) & (A))
#define _ATOMIC_FETCH_OR		   __c11_atomic_fetch_or
#define _ATOMIC_OR_FETCH(V, A, F)  (__c11_atomic_fetch_or((V), (A), (F)) | (A))
#define _ATOMIC_FETCH_ADD		   __c11_atomic_fetch_add
#define _ATOMIC_ADD_FETCH(V, A, F) (__c11_atomic_fetch_add((V), (A), (F)) + (A))
#define _ATOMIC_FETCH_SUB		   __c11_atomic_fetch_sub
#define _ATOMIC_SUB_FETCH(V, S, F) (__c11_atomic_fetch_sub((V), (S), (F)) - (S))
#elif defined(__GNUC__)
#define _ATOMIC_COMPILER_FENCE __atomic_signal_fence
#define _ATOMIC_FENCE		   __atomic_thread_fence
#define _ATOMIC_FETCH		   __atomic_load_n
#define _ATOMIC_STORE		   __atomic_store_n
#define _ATOMIC_EXCHANGE	   __atomic_exchange_n
#define _ATOMIC_COMPARE_EXCHANGE(V, O, N, S, F)      \
	__atomic_compare_exchange_n(V, O, N, TRUE, S, F)
#define _ATOMIC_COMPARE_EXCHANGE_STRONG(V, O, N, S, F) \
	__atomic_compare_exchange_n(V, O, N, FALSE, S, F)
#define _ATOMIC_FETCH_AND __atomic_fetch_and
#define _ATOMIC_AND_FETCH __atomic_and_fetch
#define _ATOMIC_FETCH_OR  __atomic_fetch_or
#define _ATOMIC_OR_FETCH  __atomic_or_fetch
#define _ATOMIC_FETCH_ADD __atomic_fetch_add
#define _ATOMIC_ADD_FETCH __atomic_add_fetch
#define _ATOMIC_FETCH_SUB __atomic_fetch_sub
#define _ATOMIC_SUB_FETCH __atomic_sub_fetch
#endif

#define AtomicCompilerFence(...) \
	_ATOMIC_COMPILER_FENCE(_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__))
#define AtomicFence(...)                                               \
	_ATOMIC_FENCE(_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__))
#define AtomicFetch(ValuePtr, ...)                           \
	_ATOMIC_FETCH(                                           \
		_ATOMIC_CONST_POINTER(ValuePtr),                     \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FETCH, __VA_ARGS__) \
	)
#define AtomicStore(ValuePtr, NewValue, ...)                 \
	_ATOMIC_STORE(                                           \
		_ATOMIC_POINTER(ValuePtr),                           \
		NewValue,                                            \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_STORE, __VA_ARGS__) \
	)
#define AtomicExchange(ValuePtr, NewValue, ...)             \
	_ATOMIC_EXCHANGE(                                       \
		_ATOMIC_POINTER(ValuePtr),                          \
		NewValue,                                           \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__) \
	)
#define AtomicCompareExchange(ValuePtr, OldPtr, NewValue, ...) \
	_ATOMIC_COMPARE_EXCHANGE(                                  \
		_ATOMIC_POINTER(ValuePtr),                             \
		OldPtr,                                                \
		NewValue,                                              \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__),   \
		_ATOMIC_FENCE_PARAM2(ATOMIC_FENCE_NONE, __VA_ARGS__)   \
	)
#define AtomicCompareExchangeStrong(ValuePtr, OldPtr, NewValue, ...) \
	_ATOMIC_COMPARE_EXCHANGE_STRONG(                                 \
		_ATOMIC_POINTER(ValuePtr),                                   \
		OldPtr,                                                      \
		NewValue,                                                    \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__),         \
		_ATOMIC_FENCE_PARAM2(ATOMIC_FENCE_NONE, __VA_ARGS__)         \
	)
#define AtomicFetchAnd(ValuePtr, Conjunct, ...)             \
	_ATOMIC_FETCH_AND(                                      \
		_ATOMIC_POINTER(ValuePtr),                          \
		Conjunct,                                           \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__) \
	)
#define AtomicAndFetch(ValuePtr, Conjunct, ...)             \
	_ATOMIC_AND_FETCH(                                      \
		_ATOMIC_POINTER(ValuePtr),                          \
		Conjunct,                                           \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__) \
	)
#define AtomicFetchOr(ValuePtr, Disjunct, ...)              \
	_ATOMIC_FETCH_OR(                                       \
		_ATOMIC_POINTER(ValuePtr),                          \
		Disjunct,                                           \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__) \
	)
#define AtomicOrFetch(ValuePtr, Disjunct, ...)              \
	_ATOMIC_OR_FETCH(                                       \
		_ATOMIC_POINTER(ValuePtr),                          \
		Disjunct,                                           \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__) \
	)
#define AtomicFetchAdd(ValuePtr, Addend, ...)               \
	_ATOMIC_FETCH_ADD(                                      \
		_ATOMIC_POINTER(ValuePtr),                          \
		Addend,                                             \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__) \
	)
#define AtomicAddFetch(ValuePtr, Addend, ...)               \
	_ATOMIC_ADD_FETCH(                                      \
		_ATOMIC_POINTER(ValuePtr),                          \
		Addend,                                             \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__) \
	)
#define AtomicFetchSub(ValuePtr, Subtrahend, ...)           \
	_ATOMIC_FETCH_SUB(                                      \
		_ATOMIC_POINTER(ValuePtr),                          \
		Subtrahend,                                         \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__) \
	)
#define AtomicSubFetch(ValuePtr, Subtrahend, ...)           \
	_ATOMIC_SUB_FETCH(                                      \
		_ATOMIC_POINTER(ValuePtr),                          \
		Subtrahend,                                         \
		_ATOMIC_FENCE_PARAM(ATOMIC_FENCE_FULL, __VA_ARGS__) \
	)

#if defined(__clang__) || defined(__GNUC__)
#define IntrinBitScanReverse(Value)                   \
	(sizeof(Value) == 8 ? 63 - __builtin_clzll(Value) \
						: 31 - __builtin_clz(Value))
#endif
