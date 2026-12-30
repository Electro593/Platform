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

#include "../context.h"

#include <shared.h>
#include <util/alloc.h>
#include <util/basic.h>
#include <util/string.h>

/** The maximum number of context extensions that can be registered. */
#define CONTEXT_EXTENSION_LIMIT 32

/** The maximum length of a context extension's key. */
#define CONTEXT_EXTENSION_NAME_LIMIT 16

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
	void * nullable Extensions[CONTEXT_EXTENSION_LIMIT];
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

/**
 * @brief Registers a context extension.
 *
 * @see #DECLARE_CONTEXT_EXTENSION
 *
 * @param Name The name of the extension.
 * @return The extension's unique index into context.Extensions.
 */
exported usize RegisterContextExtension(string Name);

/**
 * @brief Declares a new context extension.
 *
 * Cannot register more than CONTEXT_EXTENSION_LIMIT extensions. Must have a
 * corresponding #DEFINE_CONTEXT_EXTENSION somewhere in the same module.
 *
 * @param Type The type of value, must be no larger than a pointer.
 * @param Name The name of the extension, must be at most
 * CONTEXT_EXTENSION_NAME_LIMIT characters.
 */
#define DECLARE_CONTEXT_EXTENSION(Type, Name)                               \
	static_assert(sizeof(Type) <= sizeof((context) {}.Extensions[0]));      \
	static_assert(sizeof(#Name) - 1 <= CONTEXT_EXTENSION_NAME_LIMIT);       \
	extern usize G_Context##Name##Id;                                       \
	static inline Type GetContext##Name()                                   \
	{ return (Type) GetContext()->Extensions[G_Context##Name##Id]; }        \
	static inline Type SetContext##Name(Type Value)                         \
	{                                                                       \
		Type Prev									  = GetContext##Name(); \
		GetContext()->Extensions[G_Context##Name##Id] = (void *) Value;     \
		return Prev;                                                        \
	}

/**
 * @brief Defines a context extension.
 *
 * @see #DECLARE_CONTEXT_EXTENSION
 *
 * @param Name The name of the extension, must match that of
 * #DECLARE_CONTEXT_EXTENSION.
 */
#define DEFINE_CONTEXT_EXTENSION(Name)                              \
	usize G_Context##Name##Id;                                      \
	constructor static void RegisterContext##Name()                 \
	{ G_Context##Name##Id = RegisterContextExtension(STR(#Name)); }

/** @} */
