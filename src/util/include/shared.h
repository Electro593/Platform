/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#ifndef _SHARED_H
#define _SHARED_H

#define atomic			_Atomic
#define deprecated(...) [[__deprecated__ __VA_OPT__((__VA_ARGS__))]]
#define fallthrough		[[__fallthrough__]]
#define nodiscard(...)	[[__nodiscard__ __VA_OPT__((__VA_ARGS__))]]
#define noreturn		[[__noreturn__]]
#define reproducible	[[__reproducible__]]
#define unsequenced		[[__unsequenced__]]
#define unused			[[__maybe_unused__]]
#define pragma(...)		_Pragma(__VA_ARGS__)

#define OFFSET_OF(Type, Member) __builtin_offsetof(Type, Member)

#define SECTION_START(Name) __start_##Name
#define SECTION_END(Name)	__stop_##Name

#if defined(__GNUC__) || defined(__clang__)

	#define PUSH_WARNINGS() pragma("GCC diagnostic push")
	#define POP_WARNINGS()	pragma("GCC diagnostic pop")
	#define CLEAR_DEPRECATION_WARNING()                                \
		pragma("GCC diagnostic ignored \"-Wdeprecated-declarations\"")

	#define section(Name) [[gnu::__section__(#Name)]]
	#define DECLARE_SECTION(Name, ...)
	#define DEFINE_SECTION(Name, Type)           \
		extern const Type SECTION_START(Name)[]; \
		extern const Type SECTION_END(Name)[];

	#define constructor [[gnu::constructor]]
	#define destructor	[[gnu::constructor]]

	#define exported [[gnu::visibility("default")]]
	#if defined(__clang__)
		#define nonnull	 _Nonnull
		#define nullable _Nullable
		#define used	 [[gnu::used, gnu::retain]]
	#else
		#define nonnull
		#define nullable
		#define used [[gnu::used, gnu::externally_visible]]
	#endif

#elif defined(_MSC_VER)

	#define PUSH_WARNINGS()				pragma("warning(push)")
	#define POP_WARNINGS()				pragma("warning(pop)")
	#define CLEAR_DEPRECATION_WARNING() pragma("warning(disable: 4996)")

	#define section(Name) __declspec(allocate(#Name "$m"))
	#define DECLARE_SECTION(Name, ...)                       \
		pragma("section(\"" #Name "$a\", " #__VA_ARGS__ ")") \
		pragma("section(\"" #Name "$m\", " #__VA_ARGS__ ")") \
		pragma("section(\"" #Name "$z\", " #__VA_ARGS__ ")")
	#define DEFINE_SECTION(Name, Type)                                          \
		__declspec(allocate(#Name "$a"))                                        \
		const Type									SECTION_START(Name)[] = {}; \
		__declspec(allocate(#Name "$z")) const Type SECTION_END(Name)[]	  = {};

pragma("section(\".CRT$XCU\", read)");
pragma("section(\".CRT$XPU\", read)");
	#define constructor __declspec(allocate(".CRT$XCU"))
	#define destructor	__declspec(allocate(".CRT$XPU"))

	#define exported __declspec(dllexport)
	#define nonnull
	#define nullable
	#define used

#endif

typedef signed char	  s08;
typedef unsigned char u08;
static_assert(sizeof(s08) == 1, "s08 must be 8-bit!");
static_assert(sizeof(u08) == 1, "u08 must be 8-bit!");

typedef signed short   s16;
typedef unsigned short u16;
static_assert(sizeof(s16) == 2, "s16 must be 16-bit!");
static_assert(sizeof(u16) == 2, "u16 must be 16-bit!");

typedef signed int	 s32;
typedef unsigned int u32;
static_assert(sizeof(s32) == 4, "s32 must be 32-bit!");
static_assert(sizeof(u32) == 4, "u32 must be 32-bit!");

#if _WORD_SIZE == 64
	#if defined(_MSC_VER)
typedef signed long long   s64;
typedef unsigned long long u64;
	#else
typedef signed long	  s64;
typedef unsigned long u64;
	#endif
static_assert(sizeof(s64) == 8, "s64 must be 64-bit!");
static_assert(sizeof(u64) == 8, "u64 must be 64-bit!");
#endif

#if _WORD_SIZE == 64
typedef s64 ssize;
typedef u64 usize;

typedef s32 shalf;
typedef u32 uhalf;
#else
typedef s32 ssize;
typedef u32 usize;

typedef s16 shalf;
typedef u16 uhalf;
#endif

typedef float  r32;
typedef double r64;
static_assert(sizeof(r32) == 4, "r32 must be 4 bytes!");
static_assert(sizeof(r64) == 8, "r64 must be 8 bytes!");

typedef void *vptr;
typedef void (*fptr)(void);

typedef s08 b08;
typedef s16 b16;
typedef s32 b32;
typedef s64 b64;

typedef char c08;
typedef u16	 c16;
typedef u32	 c32;

#define SIZE_ALIGN_EXP (_WORD_SIZE == 64 ? 3 : 2)

#define RETURNS(...)

#define FORCE_CAST(OldType, Constant, NewType) \
	(((union {                                 \
		 OldType A;                            \
		 NewType B;                            \
	 }) {.A = (Constant)})                     \
		 .B)
#define INDEX_2D(X, Y, MaxX) ((X) + ((Y) * (MaxX)))
#define INDEX_3D(X, Y, Z, MaxX, MaxY)                \
	((X) + ((Y) * (MaxX)) + ((Z) * (MaxX) * (MaxY)))
#define SWAP(A, B, Type) \
	do {                 \
		Type _A = A;     \
		A		= B;     \
		B		= _A;    \
	} while (0)
#define MIN(A, B)				((A) < (B) ? (A) : (B))
#define MAX(A, B)				((A) > (B) ? (A) : (B))
#define FLAG_SET(Value, Flag)	(((Value) & (Flag)) == (Flag))
#define ALIGN_DOWN(Value, Size) ((Value) & ~((Size) - 1))
#define ALIGN_UP(Value, Size)	ALIGN_DOWN((Value) + ((Size) - 1), Size)

#define MASK(Bits) (((usize) 1 << (Bits)) - 1)

#define ARRAY_COUNT(Array) (sizeof(Array) / sizeof((Array)[0]))

#define _FOREACH(Name, Count, ...)                                     \
	MAC_CAT2(                                                          \
		_FOREACH_,                                                     \
		MAC_LEN(MAC_SKIP(Count, _, _, __VA_ARGS__))(Name, __VA_ARGS__) \
	)
#define _FOREACH_(Name, ...)  MAC_EVAL(MAC_EVAL(Name)(__VA_ARGS__))
#define _FOREACH_0(Name, ...) _FOREACH_(Name, __VA_ARGS__, It, Index)
#define _FOREACH_1(Name, ...) _FOREACH_(Name, __VA_ARGS__, Index)
#define _FOREACH_2(Name, ...) _FOREACH_(Name, __VA_ARGS__)

#define ARRAY_FOREACH(...) _FOREACH(_ARRAY_FOREACH, 3, __VA_ARGS__)
#define _ARRAY_FOREACH(Array, Value, I)                               \
	for (usize I = 0; I < ARRAY_COUNT(Array); I = ARRAY_COUNT(Array)) \
		for (                                                         \
			typeof(Array[0]) Value;                                   \
			I < ARRAY_COUNT(Array) && (Value = (Array)[I], TRUE);     \
			I++                                                       \
		)

#define ARRAY_FOREACH_PTR(...) _FOREACH(_ARRAY_FOREACH_PTR, 3, __VA_ARGS__)
#define _ARRAY_FOREACH_PTR(Array, Value, I)                           \
	for (usize I = 0; I < ARRAY_COUNT(Array); I = ARRAY_COUNT(Array)) \
		for (                                                         \
			typeof(Array[0]) *Value;                                  \
			I < ARRAY_COUNT(Array) && (Value = &(Array)[I], TRUE);    \
			I++                                                       \
		)

#include <macro.h>

#define ERROR(Message)                                    \
	do {                                                  \
		Platform_Assert(__FILE__, __LINE__, "", Message); \
		STOP;                                             \
	} while (0)

#define Printf(Format, ...)                                             \
	do {                                                                \
		Stack_Push();                                                   \
		string Fmt = CString(Format);                                   \
		Platform_WriteConsole(FString(Fmt __VA_OPT__(, ) __VA_ARGS__)); \
		Stack_Pop();                                                    \
	} while (0)

#define NULL	((vptr) 0)
#define FALSE	0
#define TRUE	1
#define LESS	(-1)
#define EQUAL	0
#define GREATER 1

#define TYPES        \
	ENUM(S08, s08)   \
	ENUM(S16, s16)   \
	ENUM(S32, s32)   \
	ENUM(S64, s64)   \
                     \
	ENUM(U08, u08)   \
	ENUM(U16, u16)   \
	ENUM(U32, u32)   \
	ENUM(U64, u64)   \
                     \
	ENUM(R32, r32)   \
	ENUM(R64, r64)   \
                     \
	ENUM(C08, c08)   \
	ENUM(STR, c08 *) \
                     \
	ENUM(VPTR, vptr)

typedef enum type_id {
	TYPEID_NONE,

#define ENUM(Name, Type) TYPEID_##Name,
	TYPES
#undef ENUM

		TYPEID_EXTRA_EXP = 8,
	TYPEID_MOD_EXP		 = 4,

	TYPEID_TYPE_MASK  = (1 << TYPEID_EXTRA_EXP) - 1,
	TYPEID_MOD_MASK	  = ~((1 << (32 - TYPEID_MOD_EXP)) - 1),
	TYPEID_EXTRA_MASK = ~(TYPEID_TYPE_MASK | TYPEID_MOD_MASK),

	TYPEID_MEMBER = 0x10000000,
} type_id;

#define TYPE_U32                       \
	(type) { TYPEID_U32, sizeof(u32) }
#define TYPE_U64                       \
	(type) { TYPEID_U64, sizeof(u64) }
#define TYPE_VPTR                        \
	(type) { TYPEID_VPTR, sizeof(vptr) }
#define TYPE_STR                            \
	(type) { TYPEID_STR, sizeof(string *) }

typedef struct type {
	type_id ID;
	u16		Size;
} type;

// TODO fix this whole mess up
static inline type
MakeMemberType(type_id TypeID, u32 Offset, u16 Size)
{
	return (type) {
		TYPEID_MEMBER
			| ((Offset << TYPEID_EXTRA_EXP) & TYPEID_MOD_MASK)
			| TypeID,
		Size,
	};
}

typedef s08 (*cmp_func)(vptr A, vptr B, vptr Param);
typedef usize (*hash_func)(vptr Data, vptr Param);

#ifdef _DEBUG
extern void Platform_Assert(
	const char *File,
	u32			Line,
	const char *Expression,
	const char *Message
);
static inline void Intrin_DebugBreak();
static inline void Intrin_DebugBreak();
	#define Assert(Expression, ...)    \
		(void) ((Expression)           \
				|| (Platform_Assert(   \
						__FILE__,      \
						__LINE__,      \
						#Expression,   \
						"" __VA_ARGS__ \
					),                 \
					STOP,              \
					0))
	#define STOP							  Intrin_DebugBreak()
	#define NOP								  Intrin_Nop()
	#define Debug_FillAllocated(Buffer, Size) Mem_Set(Buffer, 0xDA, Size)
	#define Debug_FillDeleted(Buffer, Size)	  Mem_Set(Buffer, 0xDD, Size)
	#define Debug_FillFreed(Buffer, Size)	  Mem_Set(Buffer, 0xDF, Size)
#else
	#include <platform/platform.h>
	#define Assert(...)						  (void) 0
	#define STOP							  Platform_Exit(-1)
	#define NOP								  (void) 0
	#define Debug_FillAllocated(Buffer, Size) (void) 0
	#define Debug_FillRemoved(Buffer, Size)	  (void) 0
	#define Debug_FillFreed(Buffer, Size)	  (void) 0
#endif

struct test_def {
	const char * nonnull Function;
	const char * nonnull Name;
	s32 (* const nonnull Test)(void * const nullable Data);
	const void * const nullable Data;
};

DECLARE_SECTION(testdef, read)
DECLARE_SECTION(test, read, execute)
#define TEST(_Function, _Name, ...)                                           \
	static s32 Test_##_Function##_##_Name(void * const nullable Data);        \
	section(testdef) static struct test_def TestDef_##_Function##_##_Name = { \
		.Function = #_Function,                                               \
		.Name	  = #_Name,                                                   \
		.Test	  = Test_##_Function##_##_Name,                               \
		.Data	  = MAC_WHEN(MAC_IS_EMPTY(__VA_ARGS__))(nullptr) __VA_ARGS__  \
	};                                                                        \
	section(test) static s32 Test_##_Function##_##_Name(                      \
		void * const nullable Data                                            \
	)

#ifdef _WIN32
// Win32 depends on some weird symbols, so we add them here
s32 _fltused;
#endif

#ifdef __MINGW32__
s32
DllMainCRTStartup()
{ return TRUE; }
#endif

#endif
