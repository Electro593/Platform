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

typedef enum test_type {
	TEST_UNIT,
	TEST_DATA,
} test_type;

typedef struct test_def {
	alignas(32) string ModuleName;
	string TestName;
	string Description;

	void (* nullable Before)();
	void (* nullable After)();

	test_type Type;
	union {
		struct {
			void (* nonnull Test)();
		} Unit;
		struct {
			void (* nonnull Test)(const void * nonnull Data);
			const void * nonnull Data;
			usize				 Stride;
			usize				 Size;
		} Data;
	};
} test_def;

DECLARE_SECTION(test, read)

#define BEFORE_EACH nullptr
#define AFTER_EACH	nullptr

#define TEST(Function, Name)                                                 \
	static void Test_##Function##_##Name();                                  \
	section(test) used static const test_def TestDef_##Function##_##Name = { \
		.ModuleName	 = STR(MODULE),                                          \
		.TestName	 = STR(#Function),                                       \
		.Description = STR(#Name),                                           \
		.Before		 = BEFORE_EACH,                                          \
		.After		 = AFTER_EACH,                                           \
		.Type		 = TEST_UNIT,                                            \
		.Unit		 = {.Test = Test_##Function##_##Name}                    \
	};                                                                       \
	static void Test_##Function##_##Name()

#define DTEST(Function, Name, Type, ...)                                     \
	static void Test_##Function##_##Name(const Type * nonnull Data);         \
	static const Type TestData_##Function##_##Name[] = {__VA_ARGS__};        \
	section(test) used static const test_def TestDef_##Function##_##Name = { \
		.ModuleName	 = STR(MODULE),                                          \
		.TestName	 = STR(#Function),                                       \
		.Description = STR(#Name),                                           \
		.Before		 = BEFORE_EACH,                                          \
		.After		 = AFTER_EACH,                                           \
		.Type		 = TEST_DATA,                                            \
		.Data		 = {                                                     \
			.Test	= (void *) Test_##Function##_##Name,                     \
			.Data	= &TestData_##Function##_##Name,                         \
			.Stride = sizeof(Type),                                          \
			.Size	= sizeof(TestData_##Function##_##Name)                   \
		}                                                                    \
	};                                                                       \
	static void Test_##Function##_##Name(const Type * nonnull Data)
