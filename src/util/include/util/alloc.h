/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/**
 * @defgroup util_alloc alloc
 * @ingroup util
 * @brief Generic allocator operations and utilities.
 *
 * @{
 */

#pragma once

#include <shared.h>

/** Allocator operation flags. */
typedef enum alloc_op : u16 {
	/**
	 * @brief Query the allocator's capabilities.
	 *
	 * Size and Align are unused. Data must be alloc_caps*. Returns nullptr.
	 */
	ALLOC_CAPS = 0x0000,

	/**
	 * @brief Allocate a new block of memory.
	 *
	 * Data is unused.
	 */
	ALLOC_NEW = 0x0001,

	/** Resize an existing block of memory. */
	ALLOC_RESIZE = 0x0002,

	/**
	 * @brief Free an existing block of memory.
	 *
	 * Size and Align are unused. Returns nullptr.
	 */
	ALLOC_FREE = 0x0004,

	/**
	 * @brief Check whether the allocator owns a given block of memory.
	 *
	 * Size and Align are unused. Returns a non-null pointer on success, or
	 * nullptr on failure.
	 */
	ALLOC_OWNS = 0x0008,

	ALLOC_PUSH	  = 0x0010,
	ALLOC_POP	  = 0x0020,
	ALLOC_RESET	  = 0x0040,
	ALLOC_DESTROY = 0x0080,
} alloc_op;

/** Baseline capabilities of an allocator, queried by AllocCaps(). */
typedef struct alloc_caps {
	/**
	 * @brief Whether the allocator can be used across multiple threads without
	 * any additional synchronization logic.
	 */
	bool Multithreaded;

	/** The default power-of-two alignment when left unspecified. */
	u08 DefaultAlign;

	/**
	 * @brief A bitmask of the allocator's supported operations. Unsupported
	 * operations will act as no-ops.
	 */
	alloc_op SupportedOps;
} alloc_caps;

/**
 * @brief An allocator's dispatch procedure.
 *
 * This function controls all operations of the allocator, based on Op.
 *
 * @param[in] AllocData A pointer to this allocator's context data.
 * @param Op The operation to perform.
 * @param[in, out] Data A pointer to any input data, or nullptr.
 * @param Size A number of bytes to allocate.
 * @param Align A power-of-two alignment.
 * @return A pointer to any returned data, or nullptr.
 */
typedef void *(*alloc_Proc)(
	void * nullable AllocData,
	alloc_op		Op,
	void * nullable Data,
	usize			Size,
	u08				Align
);

/**
 * @brief A generic memory allocator closure.
 *
 * @see alloc_op, alloc_Proc
 * @see AllocNew(), AllocResize(), AllocFree()
 * @see AllocPush(), AllocPop()
 * @see AllocReset(), AllocDestroy()
 * @see AllocCaps(), alloc_caps
 */
typedef struct allocator {
	/** The allocator's data. */
	void * nullable Data;

	/** The allocator's dispatch procedure. */
	nonnull alloc_Proc Proc;
} allocator;

/**
 * @brief Queries an allocator's capabilities.
 *
 * @see #ALLOC_CAPS
 *
 * @param Allocator The allocator to query.
 * @return The allocator's capabilities.
 */
nodiscard() alloc_caps AllocCaps(allocator Allocator);

/**
 * @brief Allocates a new block of memory.
 *
 * The returned memory must be freed via alloc_Free unless its allocator
 * doesn't support freeing (such as a bump allocator). The returned memory
 * must not be used after being freed.
 *
 * @param Allocator The allocator to allocate from.
 * @param Size The number of bytes to allocate.
 * @param Align The minimum power-of-two alignment of any newly allocated data,
 * or alloc_caps.DefaultAlign when zero.
 * @return A pointer to the newly allocated memory.
 * @retval nullptr Size is zero.
 * @retval nullptr Not enough memory could be acquired.
 * @retval nullptr Allocator does not support #ALLOC_NEW.
 */
nodiscard() void * nullable
AllocNew(allocator Allocator, usize Size, u08 Align);

/**
 * @brief Resizes an existing block of memory.
 *
 * Data must be treated as if it was freed by AllocResize(). The returned
 * pointer may or may not have the same value as Data. Any data beyond Size
 * bytes must be treated as undefined. Data must have been allocated by
 * Allocator.
 *
 * @pre Allocator must support #ALLOC_RESIZE.
 *
 * @param Allocator The allocator that Data was allocated from.
 * @param[in] Data A pointer to the memory to resize.
 * @param Size The number of bytes to resize to.
 * @param Align The minimum power-of-two alignment of the memory buffer, or
 * alloc_caps.DefaultAlign when zero. May be different than Data's original
 * alignment.
 * @return A pointer to the newly resized memory.
 * @retval nullptr Size is zero.
 * @retval nullptr Not enough memory could be acquired.
 * @retval nullptr Allocator does not support #ALLOC_RESIZE.
 */
nodiscard() void * nullable AllocResize(
	allocator Allocator,
	void * nullable restrict Data,
	usize Size,
	u08	  Align
);

/**
 * @brief Frees an allocated block of memory.
 *
 * Data must not be used afterward, and to help avoid bugs, should usually be
 * set to nullptr. Data must have been allocated by Allocator.
 *
 * @note No-op if Allocator doesn't support #ALLOC_FREE.
 *
 * @param Allocator The allocator that Data was allocated from.
 * @param[in] Data A pointer to the memory to free. This function is a no-op if
 * null.
 */
void AllocFree(allocator Allocator, void * nullable restrict Data);

/**
 * @brief Queries whether an allocator owns a block of memory.
 *
 * @param Allocator The allocator to query.
 * @param[in] Data A pointer to the data to check ownership on.
 * @retval true Allocator owns Data.
 * @retval false Allocator does not own Data.
 * @retval false Allocator does not support #ALLOC_OWNS.
 */
bool AllocOwns(allocator Allocator, void * nullable restrict Data);

/**
 * @brief Allocate a new block of memory from context.Allocator.
 *
 * See AllocNew() for details.
 *
 * @param Size The number of bytes to allocate.
 * @return A pointer to the allocated data, or nullptr on error.
 */
void * nullable Alloc(usize Size);

/**
 * @brief Allocate an explicitly-aligned block of memory from context.Allocator.
 *
 * See AllocNew() for details.
 *
 * @param Size The number of bytes to allocate.
 * @param Align The minimum power-of-two alignment of the allocated data. Will
 * be raised to be at least alloc_caps.MinAlign.
 * @return A pointer to the allocated data, or nullptr on error.
 */
void * nullable AllocAligned(usize Size, u08 Align);

/**
 * @brief Reallocate an existing block of memory with a new size.
 *
 * Data must have been allocated from context.Allocator. See AllocResize() for
 * details.
 *
 * @param[in] Data A pointer to the data to resize. Must not be used afterward.
 * @param Size The number of bytes to resize to.
 * @return A pointer to the resized data, or nullptr on error.
 */
void * nullable Realloc(void * nullable restrict Data, u08 Size);

/**
 * @brief Reallocate an existing block of memory with a new size and alignment.
 *
 * Data must have been allocated from context.Allocator. See AllocResize() for
 * details.
 *
 * @param[in] Data A pointer to the data to resize. Must not be used afterward.
 * @param Size The number of bytes to resize to.
 * @param Align The minimum power-of-two alignment of the resized data. Will be
 * raised to be at least alloc_caps.MinAlign.
 * @return A pointer to the resized data, or nullptr on error.
 */
void * nullable
ReallocAligned(void * nullable restrict Data, usize Size, u08 Align);

/**
 * @brief Free an allocated block of memory.
 *
 * Data must have been allocated from context.Allocator. See AllocFree() for
 * details.
 *
 * @param[in] Data A pointer to the data to free. Must not be used afterward.
 */
void Free(void * nullable restrict Data);

/**
 * @brief Allocate a new block of memory from context.TempAllocator.
 * @copydetails Alloc
 */
void * nullable AllocTemp(usize Size);

/**
 * @brief Allocate an explicitly-aligned block of memory from
 * context.TempAllocator.
 * @copydetails AllocAligned
 */
void * nullable AllocTempAligned(usize Size, u08 Align);

// TODO: Macro frame cleanup
void TempFrame();

void ResetTemp();

/** @} */
