/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/**
 * @file
 * @ingroup util
 * 
 * @defgroup util_context util/context
 * @brief Thread-local context stack.
 * 
 * @{
 */

#pragma once

#include <shared.h>
#include <util/alloc.h>

/**
 * @brief A thread context entry.
 *
 * Stores a thread-local data stack, allowing thread context to be pushed and
 * modified before calling library functions.
 */
typedef struct context {
	/** The previous context entry. */
	struct context * nullable Parent;

	/** The alloctor to use when calling Alloc(). */
	allocator Allocator;

	/** The allocator to use when calling TempAlloc(). */
	allocator TempAllocator;
} context;

/**
 * @brief Gets the thread's topmost context entry.
 *
 * The context is thread-local and usually stored on the stack. Avoid storing or
 * passing it anywhere, especially to other threads.
 *
 * @return A pointer to the current context.
 */
exported context * nonnull GetContext();

/**
 * @brief Pushes a new thread context entry.
 *
 * @param[out] Context A pointer to the uninitialized context frame. It will be
 * initialized with the current context entry's value.
 */
exported void PushContext(context * restrict nonnull Context);

/**
 * @brief Pops off the topmost thread context entry.
 */
exported void PopContext();

/**
 * @brief Manages a new thread context entry for the following block.
 *
 * The context entry will be stored on the stack, and automatically popped when
 * the block ends.
 *
 * Avoid using `break` or `continue` directly within the block,
 * as those will be consumed by the hidden for-loop rather than any parent
 * blocks, and `break` will prevent the context entry from being popped.
 *
 * @code{.c}
 * 	CTX(Ctx, Logger = MyLogger, Assert = MyAssert) {
 * 		Assert(Ctx.Assert == MyAssert, "This is using my custom MyAssert!");
 * 	}
 * @endcode
 *
 * @param Context The name of the context entry variable.
 * @param ... Comma-separated expression for initializing Context.
 */
#define CTX(Context, ...)                                                      \
	for (                                                                      \
		context Context; PushContext(&Context), (__VA_ARGS__), Context.Parent; \
		PopContext(), Context.Parent = nullptr                                 \
	)

/**
 * @brief Sets the default allocator to the temp allocator for the following
 * block.
 *
 * Useful for having library functions allocate onto the temporary allocator
 * even if they call Alloc().
 */
#define TEMP CTX (TEMP, TEMP.Allocator = TEMP.TempAllocator)

/**
 * @brief Sets the temp allocator to the default allocator for the following
 * block.
 *
 * Useful for having temporary library allocations, such as string.c functions,
 * use the default allocator instead.
 */
#define NOTEMP CTX (TEMP, TEMP.TempAllocator = TEMP.Allocator)

/** @} */
