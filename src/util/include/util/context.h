/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/**
 * @defgroup util_context context
 * @ingroup util
 * @brief Thread-local context stack.
 *
 * @{
 */

#pragma once

#include <shared.h>
#include <util/alloc.h>
#include <util/basic.h>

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

	/** The assertion handler to use when Assert() fails. */
	nullable basic_Assert Assert;

	/** Extension slots, for user-specific context. */
	void * nullable Extensions[32];
} context;

/**
 * @brief Gets the thread's topmost context entry.
 *
 * The context is thread-local and usually stored on the stack. Avoid storing or
 * passing it anywhere, especially to other threads.
 *
 * @return A pointer to the current context.
 */
pure nodiscard() exported context * nonnull GetContext();

/**
 * @brief Pushes a new thread context entry.
 *
 * @param[out] Context A pointer to the uninitialized context frame. It will be
 * initialized with the current context entry's value.
 */
exported void PushContext(context * restrict nonnull Context);

/**
 * @brief Pops thread context entries.
 *
 * All context entries after Context will be popped as well.
 *
 * @param[in] Context A pointer to the context entry to pop.
 */
exported void PopContext(const context * restrict nonnull Context);

/**
 * @brief Manages a new thread context entry for the following block.
 *
 * The context entry will be stored on the stack, and automatically popped when
 * the block ends. Note that `break` and `continue` will be consumed by the
 * hidden for-loop rather than applying to any outer blocks.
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
#define CTX(Context, ...)                                                \
	for (                                                                \
		context Context cleanup(PopContext),                             \
		*Context##_ =                                                    \
			(PushContext(&Context) __VA_OPT__(, __VA_ARGS__), &Context); \
		Context##_;                                                      \
		Context##_ = nullptr                                             \
	)

/**
 * @brief Sets the default allocator to the temp allocator for the following
 * block.
 *
 * Useful for having library functions allocate onto the temporary allocator
 * even if they call Alloc().
 *
 * Due to variable shadowing, avoid nesting TMP.
 */
#define TMP CTX (TMP, TMP.Allocator = TMP.TempAllocator)

DEFINE_SECTION(ctxext, u08)

/**
 * @brief The total number of registered extensions so far.
 *
 * @code{.c}
 * #define MY_EXTENSION_ID CONTEXT_EXTENSION_COUNT
 * @endcode
 */
#define REGISTER_EXTENSION(Type, Name)                                  \
	section(ctxext) alignas(1) u08 G_Context##Name##_;                  \
	static_assert(sizeof(Type) <= sizeof(void *));                      \
	static inline Type GetContext##Name()                               \
	{                                                                   \
		Assert(                                                         \
			(usize) (&G_Context##Name##_ - SECTION_START(ctxext))       \
			< ARRAY_COUNT((context) {}.Extensions)                      \
		);                                                              \
		return (Type) GetContext()                                      \
			->Extensions[&G_Context##Name##_ - SECTION_START(ctxext)];  \
	}                                                                   \
	static inline Type SetContext##Name(Type Value)                     \
	{                                                                   \
		Type Prev = GetContext##Name();                                 \
		GetContext()                                                    \
			->Extensions[&G_Context##Name##_ - SECTION_START(ctxext)] = \
			(void *) Value;                                             \
		return Prev;                                                    \
	}

/** @} */
