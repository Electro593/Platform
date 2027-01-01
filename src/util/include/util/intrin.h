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

[[gnu::vector_size(16)]] typedef u08 v16u8;
[[gnu::aligned(1)]] typedef v16u8	 vu16u8;

#ifdef X64

static inline u16
Intrin_ByteSwap16(u16 Value)
{
	__asm__("xchg ah, al" : "+a"(Value));
	return Value;
}

static inline u32
Intrin_ByteSwap32(u32 Value)
{
	__asm__("bswap %0" : "+r"(Value));
	return Value;
}

static inline u64
Intrin_ByteSwap64(u64 Value)
{
	__asm__("bswapq %0" : "+r"(Value));
	return Value;
}

static inline u64
Intrin_Popcount64(u64 Value)
{
	__asm__("popcnt %0, %0" : "+r"(Value));
	return Value;
}

static inline u64
Intrin_ReadTimeStampCounter()
{
	u64 Result;
	__asm__ volatile(
		"rdtsc\n"
		"shlq rdx, 32\n"
		"orq rax, rdx\n"
		: "=a"(Result)
	);
	return Result;
}

static inline b08
Intrin_BitScanForward64(u32 *Index, u64 Value)
{
	u64 Index64;
	__asm__("bsf %0, %1" : "=r"(Index64) : "r"(Value));
	*Index = Index64;
	return Value != 0;
}

static inline b08
Intrin_BitScanReverse32(u32 *Index, u32 Value)
{
	__asm__("bsr %0, %1" : "=r"(*Index) : "r"(Value));
	return Value != 0;
}

static inline b08
Intrin_BitScanReverse64(u32 *Index, u64 Value)
{
	u64 Index64;
	__asm__("bsr %0, %1" : "=r"(Index64) : "r"(Value));
	*Index = Index64;
	return Value != 0;
}

	#define Intrin_BitScanForward MAC_CAT2(Intrin_BitScanForward, SIZE_BITS)
	#define Intrin_BitScanReverse MAC_CAT2(Intrin_BitScanReverse, SIZE_BITS)

static inline r32
Intrin_Sqrt_R32(r32 Value)
{
	__asm__("sqrtss %0, %1" : "+x"(Value));
	return Value;
}

typedef __builtin_va_list va_list;
	#define VA_Start(Args, ...) __builtin_c23_va_start(Args)
	#define VA_Next(Args, Type) __builtin_va_arg(Args, Type)
	#define VA_Copy(Dest, Src)	__builtin_va_copy(Dest, Src)
	#define VA_End(Args)		__builtin_va_end(Args)

static inline u32
Intrin_Exchange32(atomic u32 *Data, u32 Value)
{
	__asm__ volatile("lock xchg %2, %1" : "+r"(Value), "+m"(*Data)::"memory");
	return Value;
}

static inline u08
Intrin_CompareExchange08(atomic u08 *Value, u08 Target, u08 NewValue)
{
	__asm__ volatile("lock cmpxchg %1, %2"
					 : "+a"(Target), "+m"(*Value)
					 : "r"(NewValue)
					 : "memory");
	return Target;
}

static inline u16
Intrin_CompareExchange16(atomic u16 *Value, u16 Target, u16 NewValue)
{
	__asm__ volatile("lock cmpxchg %1, %2"
					 : "+a"(Target), "+m"(*Value)
					 : "r"(NewValue)
					 : "memory");
	return Target;
}

static inline u32
Intrin_CompareExchange32(atomic u32 *Value, u32 Target, u32 NewValue)
{
	__asm__ volatile("lock cmpxchg %1, %2"
					 : "+a"(Target), "+m"(*Value)
					 : "r"(NewValue)
					 : "memory");
	return Target;
}

static inline u64
Intrin_CompareExchange64(atomic u64 *Value, u64 Target, u64 NewValue)
{
	__asm__ volatile("lock cmpxchg %1, %2"
					 : "+a"(Target), "+m"(*Value)
					 : "r"(NewValue)
					 : "memory");
	return Target;
}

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

#define IntrinBreakpoint __builtin_debugtrap

#define IntrinCountTrailingZeroes(Value, ...)       \
	__builtin_ctzg(Value __VA_OPT__(, __VA_ARGS__))
#define IntrinCountLeadingZeroes(Value, ...)        \
	__builtin_clzg(Value __VA_OPT__(, __VA_ARGS__))

#define IntrinBitScanForward(Value, ...)          \
	IntrinCountTrailingZeroes(Value, __VA_ARGS__)
#define IntrinBitScanReverse(Value, ...)                                   \
	(sizeof(Value) * 8 - 1 - IntrinCountLeadingZeroes(Value, __VA_ARGS__))

api(util) void * nonnull memset(void * nonnull Dest, s32 Byte, usize Size);
api(util) void * nonnull
memcpy(void * nonnull Dest, const void * nonnull Src, usize Size);
api(util) void * nonnull
memmove(void * nonnull Dest, const void * nonnull Src, usize Size);
api(util) s32
memcmp(const void * nonnull A, const void * nonnull B, usize Size);

#ifdef _DEBUG
static inline void * nonnull
MemSet(void * nonnull Dest, s32 Byte, usize Size)
{ return __builtin_memset(Dest, Byte, Size); }

static inline void * nonnull
MemCpy(void * nonnull Dest, const void * nonnull Src, usize Size)
{ return __builtin_memcpy(Dest, Src, Size); }

static inline void * nonnull
MemMove(void * nonnull Dest, const void * nonnull Src, usize Size)
{ return __builtin_memmove(Dest, Src, Size); }

static inline s32
MemCmp(const void * nonnull A, const void * nonnull B, usize Size)
{ return __builtin_memcmp(A, B, Size); }
#else
	#define MemSet	__builtin_memset
	#define MemCpy	__builtin_memcpy
	#define MemMove __builtin_memmove
	#define MemCmp	__builtin_memcmp
#endif

nodiscard() static inline void * nullable
GuardedCopy(void * nullable Dest, const void * nullable Src, usize Size)
{
	if (!Dest) return nullptr;
	if (Src) return __builtin_memmove(Dest, Src, Size);
	return __builtin_memset(Dest, 0, Size);
}

#define MemClear(Dest, Size) MemSet((Dest), 0, Size)
#define MemClearT(Dest)		 MemSet((Dest), 0, sizeof(*(Dest)))
#define MemSetT(Dest, Byte)	 MemSet((Dest), (Byte), sizeof(*(Dest)))
#define MemCpyT(Dest, Src)                                      \
	MemCpy((Dest), (Src), MIN(sizeof(*(Dest)), sizeof(*(Src))))
#define MemMoveT(Dest, Src)                                      \
	MemMove((Dest), (Src), MIN(sizeof(*(Dest)), sizeof(*(Src))))
#define MemCmpT(A, B) MemCmp((A), (B), MIN(sizeof(*(A)), sizeof(*(B))))
