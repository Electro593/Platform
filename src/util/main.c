/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/// @brief This is a special, preloaded module that all other modules depend on.
/// It provides core system services and utilities, ranging from memory
/// allocation to arithmetic and string manipulation. It *must* be present
/// upon load since the platform module relies on it as well.
///
/// The following utilities are provided:
///  - bigint: Large, multi-word integer arithmetic.
///  - file: Helpers to read and operate on files.
///  - font: Load, parse, and query .ttf files.
///  - intrin: Architecture-specific intrinsics.
///  - memory: Memory allocators and memset/cpy/cmp.
///  - msdf: Multi-channel signed distance field glyph generation.
///  - scalar: Primitive integer and float operations.
///  - set: Collection data structures, such as hashmaps and lists.
///  - string: String constructors and operations, including formatting.
///  - vector: Multi-dimensional primitive array operations.

#include "bigint.spec.c"
#include "string.spec.c"

#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>
#include <util/tls.h>

#define UTIL_MODULE_NAME CStringL("util")

typedef struct util_state {
	usize StackSize;
	tls	  Tls;
} util_state;

typedef struct util_tls {
	stack *Stack;
} util_tls;

static util_state _G;

exported void
Load(platform_state *Platform, platform_module *Module)
{
	if (Module) Module->Data = &_G;
}

#define TEST(FunctionName, TestName, TestCode)                              \
	static void Test_##FunctionName##_##TestName(void) { MAC_ALL TestCode }
BIGINT_TESTS
STRING_TESTS
#undef TEST

exported void
Init(platform_state *Platform)
{
	b08 RunTests = FALSE;
	for (usize I = 1; I < Platform->ArgCount; I++) {
		if (String_Cmp(Platform->Args[I], CStringL("-RunTests")) == 0) {
			RunTests = TRUE;
			break;
		}
	}

	if (RunTests) {
		Stack_Push();

#define TEST(FunctionName, TestName, TestCode)                    \
	Platform_WriteConsole(                                        \
		CStringL("Testing " #FunctionName ": " #TestName "...\n") \
	);                                                            \
	Test_##FunctionName##_##TestName();

		Platform_WriteConsole(CStringL("\n===== BigInt Tests ======\n"));
		BIGINT_TESTS

		Platform_WriteConsole(CStringL("\n===== String Tests ======\n"));
		STRING_TESTS

#undef TEST

		Platform_WriteConsole(CStringL("\nAll tests passed!\n"));
		Stack_Pop();
	}
}
