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
#include <util/string.h>

typedef struct test_def {
	alignas(32) string Description;
	void (* nonnull Test)(const void * nullable Data);
	const void * nullable Data;
	usize				  Stride;
	usize				  Size;
} test_def;

DECLARE_SECTION(test, read)

#define TEST(Function, Name)                                                 \
	static void Test_##Function##_##Name();                                  \
	section(test) used static const test_def TestDef_##Function##_##Name = { \
		.Description = STR(__FILE__ ": " #Function " " #Name),               \
		.Test		 = (void *) Test_##Function##_##Name                     \
	};                                                                       \
	static void Test_##Function##_##Name()

#define DTEST(Function, Name, Type, ...)                                     \
	static void Test_##Function##_##Name(const Type * nonnull Data);         \
	static const Type[] TestData_##Function##_##Name = {__VA_ARGS__};        \
	section(test) used static const test_def TestDef_##Function##_##Name = { \
		.Description = STR(__FILE__ ": " #Function " " #Name),               \
		.Test		 = (void *) Test_##Function##_##Name,                    \
		.Data		 = &TestData_##Function##_##Name,                        \
		.Stride		 = sizeof(Type),                                         \
		.Size		 = sizeof(TestData_##Function##_##Name)                  \
	};                                                                       \
	static void Test_##Function##_##Name(const Type * nonnull Data)
