/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/**
 * @defgroup util_basic basic
 * @ingroup util
 * @brief Shared common utilities.
 *
 * @{
 */

#pragma once

#include <os.h> // IWYU pragma: keep
#include <shared.h>
#include <util/intrin.h>
#include <util/string.h>

/** Represents a location in the source code at runtime. */
typedef struct location {
	/** The path to the current module. */
	string Module;

	/** The path to the current file. */
	string File;

	/** The 1-indexed line number, or 0 for no line. */
	usize Line;
} location;

/**
 * @brief Triggers an assertion.
 * @see DispatchAssert()
 */
typedef void (*basic_Assert)(
	s32		 ExitCode,
	location Location,
	string	 Expression,
	string	 Message,
	va_list	 Args
);

/** Gets the current source location. */
#define CurrentLocation() ((location) {STR8(MODULE), STR8(__FILE__), __LINE__})

/**
 * @brief Converts a location to a formatted string.
 *
 * @param Location The location to format.
 * @return The formatted string.
 */
api(util) string LocationToString(location Location);

/**
 * @brief Makes a simple string describing the assertion.
 *
 * @param Location The location where the assertion failed.
 * @param Expression The failed expression which triggered the assertion.
 * @param Message The reason for the assertion.
 * @param Args Variadic arguments to be formatted by Message.
 */
api(util) string FormatAssert(
	location Location,
	string	 Expression,
	string	 Message,
	va_list	 Args
);

/**
 * @brief Calls the current assertion handler, if applicable.
 *
 * This assumes any asserted check has already failed.
 *
 * @param ExitCode The code to exit with, or 0 for a non-fatal assertion.
 * @param Location The location where the assertion failed.
 * @param Expression The failed expression which triggered the assertion.
 * @param Message The reason for the assertion.
 * @param ... Variadic arguments to be formatted by Message.
 */
api(util) void DispatchAssert(
	s32		 ExitCode,
	location Location,
	string	 Expression,
	string	 Message,
	...
);

#define ASSERT__(X, E, M, ...)                                       \
	DispatchAssert(                                                  \
		X,                                                           \
		CurrentLocation(),                                           \
		E,                                                           \
		MAC_IF_EMPTY (M)(nullstr, STR8(M)) __VA_OPT__(, __VA_ARGS__) \
	)
#define ASSERT_(X, E, ...)                                       \
	ASSERT__(X, E, MAC_HEAD(__VA_ARGS__), MAC_REST(__VA_ARGS__))

#ifdef _DEBUG
	/**
	 * @brief Asserts that an expression is true.
	 *
	 * Expands to a no-op on release builds.
	 *
	 * @param Expression The expression to assert.
	 * @param ... An optional reason message and format args.
	 */
	#define Assert(Expression, ...)                                  \
		((Expression) ? (void) 0                                     \
					  : (ASSERT_(0, STR8(#Expression), __VA_ARGS__), \
						 IntrinBreakpoint()))

	/**
	 * @brief Invokes the assertion handler with a fatal error code.
	 *
	 * Panic() should be called when an unrecoverable error occurs, to
	 * immediately terminate the process.
	 *
	 * @param ... An optional reason message and format args.
	 */
	#define Panic(...)                                                     \
		(ASSERT_(0, nullstr, __VA_ARGS__), IntrinBreakpoint(), OsExit(-1))

	/**
	 * @brief Requires that an expression is true.
	 *
	 * If the expression is false, the assertion handler is invoked with a fatal
	 * error code and the process is terminated.
	 *
	 * @param Expression The expression to check.
	 * @param ... An optional reason message and format args.
	 */
	#define Require(Expression, ...)                                 \
		((Expression) ? (void) 0                                     \
					  : (ASSERT_(0, STR8(#Expression), __VA_ARGS__), \
						 IntrinBreakpoint(),                         \
						 OsExit(-1)))
#else
	#define Assert(Expression, ...) ((void) 0)
	#define Panic(...) (ASSERT_(-1, nullstr, __VA_ARGS__), OsExit(-1))
	#define Require(Expression, ...)                                      \
		((Expression)                                                     \
			 ? (void) 0                                                   \
			 : (ASSERT_(-1, STR8(#Expression), __VA_ARGS__), OsExit(-1)))
#endif

/**
 * @brief Verify that a pointer is not nullable.
 *
 * @param Value The pointer to check.
 * @return Value as a non-nullable pointer.
 */
static inline void * nonnull
AssertNonnull(void * nullable Value)
{
	Assert(Value, "cannot be null");
	return (void * nonnull) Value;
}

/**
 * @brief Verify that a const pointer is not nullable.
 *
 * @param Value The pointer to check.
 * @return Value as a non-nullable const pointer.
 */
static inline const void * nonnull
AssertNonnullConst(const void * nullable Value)
{
	Assert(Value, "cannot be null");
	return (const void * nonnull) Value;
}

/** @} */
