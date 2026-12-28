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
#include <util/basic.h>
#include <util/string.h>

typedef enum test_type {
	TEST_UNIT,
	TEST_DATA,
} test_type;

typedef struct test_def {
	location Location;
	string	 TestName;
	string	 Description;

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

#define BEFORE_EACH nullptr
#define AFTER_EACH	nullptr

#define TEST(Function, Name)                                            \
	static void Test_##Function##_##Name();                             \
	section(test) static const test_def TestDef_##Function##_##Name = { \
		.Location	 = CurrentLocation(),                               \
		.TestName	 = STR(#Function),                                  \
		.Description = STR(#Name),                                      \
		.Before		 = BEFORE_EACH,                                     \
		.After		 = AFTER_EACH,                                      \
		.Type		 = TEST_UNIT,                                       \
		.Unit		 = {.Test = Test_##Function##_##Name}               \
	};                                                                  \
	static void Test_##Function##_##Name()

#define DTEST(Function, Name, DataType, ...)                              \
	static void Test_##Function##_##Name(const DataType * nonnull Data);  \
	static const DataType TestData_##Function##_##Name[] = {__VA_ARGS__}; \
	section(test) static const test_def TestDef_##Function##_##Name = {   \
		.Location	 = CurrentLocation(),                                 \
		.TestName	 = STR(#Function),                                    \
		.Description = STR(#Name),                                        \
		.Before		 = BEFORE_EACH,                                       \
		.After		 = AFTER_EACH,                                        \
		.Type		 = TEST_DATA,                                         \
		.Data		 = {                                                  \
			.Test	= (void *) Test_##Function##_##Name,                  \
			.Data	= &TestData_##Function##_##Name,                      \
			.Stride = sizeof(DataType),                                   \
			.Size	= sizeof(TestData_##Function##_##Name)                \
		}                                                                 \
	};                                                                    \
	static void Test_##Function##_##Name(const DataType * nonnull Data)
