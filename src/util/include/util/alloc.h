/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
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
#include <util/array.h>
#include <util/string.h>

/** An opaque allocator frame marker. */
typedef struct alloc_frame alloc_frame;

/**
 * @brief Allocator operation flags.
 *
 * An allocator may support additional, nonstandard operations. If so, it must
 * define its own operation flags within #ALLOC_CUSTOM's mask.
 */
typedef enum alloc_op : u32 {
	/**
	 * @brief Allocate a new block of memory.
	 *
	 * Data is unused.
	 */
	ALLOC_NEW = 0x0001,

	/**
	 * @brief Free an existing block of memory.
	 *
	 * Size and Align are unused. Returns nullarr.
	 */
	ALLOC_FREE = 0x0002,

	/** Resize an existing block of memory, in-place if possible. */
	ALLOC_RESIZE = 0x0004,

	/** Push or pop frames on the allocator's stack. */
	ALLOC_FRAME = 0x0008,

	/**
	 * @brief Push frames on the allocator's stack.
	 *
	 * Data, Size, and Align are unused.
	 *
	 * A non-null empty array is returned on success, or nullarr on failure.
	 */
	ALLOC_PUSH = ALLOC_FRAME | ALLOC_NEW,

	/**
	 * @brief Push or pop frames on the allocator's stack.
	 *
	 * Size, and Align are unused.
	 *
	 * Data is the frame to pop. Returns nullarr.
	 */
	ALLOC_POP = ALLOC_FRAME | ALLOC_FREE,

	/**
	 * @brief Hint to return free memory to the backing allocator.
	 *
	 * Even if an allocator supports this op, it may choose to do nothing even
	 * if it has available free memory.
	 *
	 * All parameters are unused. Returns nullarr.
	 */
	ALLOC_TRIM = 0x0010,

	/**
	 * @brief Free all memory allocated by this allocator.
	 *
	 * All parameters are unused. Returns nullarr.
	 */
	ALLOC_RESET = 0x0020,

	/**
	 * @brief Destroy this allocator.
	 *
	 * All parameters are unused. Returns nullarr.
	 */
	ALLOC_DESTROY = 0x0040,

	/**
	 * @brief Check whether the allocator owns a given block of memory.
	 *
	 * Size and Align are unused. Returns a non-null array on success, or
	 * nullarr on failure.
	 */
	ALLOC_OWNS = 0x0100,

	/**
	 * @brief Query the allocator's capabilities.
	 *
	 * Size and Align are unused. Data is the alloc_caps output array. Returns
	 * nullarr.
	 */
	ALLOC_CAPS = 0x0200,

	/**
	 * @brief Query run-time stats about the allocator.
	 *
	 * Size and Align are unused. Data is the alloc_stats output array. Returns
	 * nullarr.
	 */
	ALLOC_STATS = 0x0400,

	/** Available flag space for custom operation flags. */
	ALLOC_CUSTOM = 0xFFFF0000
} alloc_op;

/** Baseline capabilities of an allocator, queried by AllocCaps(). */
typedef struct alloc_caps {
	/**
	 * Whether the allocator can be used across multiple threads without any
	 * additional synchronization logic.
	 */
	bool Multithreaded;

	/** Whether the allocator can request more capacity as needed. */
	bool Growable;

	/**
	 * A bitmask of the allocator's supported operations. Unsupported operations
	 * will act as no-ops.
	 */
	alloc_op SupportedOps;

	/**
	 * The minimum allocatable size. Any sizes less than this are rounded up.
	 * Must not be zero.
	 */
	usize Granularity;

	/**
	 * The default power-of-two alignment when left unspecified. Must not be
	 * zero.
	 */
	usize DefaultAlign;

	/**
	 * The maximum supported allocation size. Any allocations larger than this
	 * will return nullarr. Must not be zero. USIZE_MAX represents "as much as
	 * the backing allocator will allow".
	 */
	usize MaxSize;

	/** A human-readable string describing the allocator. */
	string Name;
} alloc_caps;

/**
 * @brief Run-time stats about the allocator.
 *
 * Values will be USIZE_MAX if not applicable.
 */
typedef struct alloc_stats {
	/** The number of bytes currently allocated by objects. */
	usize Used;

	/** The number of bytes reserved from the backing allocator. */
	usize Reserved;

	/** The number of bytes available before more capacity is needed. */
	usize Free;

	/** The current number of allocated objects. */
	usize CurrentAllocations;

	/** The total objects allocated over the allocator's lifetime. */
	usize TotalAllocations;

	/** The current number of pushed frames. */
	usize CurrentFrames;

	/** The total frames pushed over the allocator's lifetime. */
	usize TotalFrames;
} alloc_stats;

/**
 * @brief An allocator's dispatch procedure.
 *
 * This function controls all operations of the allocator, based on Op.
 *
 * @param[in] AllocData A pointer to this allocator's context data.
 * @param Op The operation to perform.
 * @param Data An input array.
 * @param Size A number of bytes to allocate.
 * @param Align A power-of-two alignment.
 * @return An output array, or nullarr on no-op or unsupported operation.
 */
typedef array (*alloc_Proc)(
	void * nullable AllocData,
	alloc_op		Op,
	array			Data,
	usize			Size,
	usize			Align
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
	nullable alloc_Proc Proc;
} allocator;

/** Metadata for FixedAllocator. */
typedef struct fixed_alloc {
	/** The fixed-size backing to allocate from. */
	array Backing;

	/** A cursor pointer into Backing. */
	usize Used;
} fixed_alloc;

/**
 * @brief Queries an allocator's capabilities.
 *
 * @see #ALLOC_CAPS
 *
 * @param Allocator The allocator to query.
 * @return The allocator's capabilities.
 */
pure nodiscard() api(util) alloc_caps AllocCaps(allocator Allocator);

/**
 * @brief Allocates a new block of memory.
 *
 * The returned memory must be freed via AllocFree unless its allocator
 * doesn't support freeing (such as a bump allocator). The returned memory
 * must not be used after being freed.
 *
 * @param Allocator The allocator to allocate from.
 * @param Size The number of bytes to allocate.
 * @param Align The minimum power-of-two alignment of any newly allocated data,
 * or alloc_caps.DefaultAlign when zero.
 * @return A newly allocated array.
 * @retval nullarr Size is zero.
 * @retval nullarr Not enough memory could be acquired.
 * @retval nullarr Allocator does not support #ALLOC_NEW.
 */
nodiscard() api(util) array
AllocNew(allocator Allocator, usize Size, usize Align);

/**
 * @brief Resizes an existing block of memory.
 *
 * The returned array may or may not have the same value as Data. Any data
 * beyond Size bytes must be treated as undefined. Data must have been allocated
 * by Allocator.
 *
 * On success (non-nullarr returned), Data must be treated as freed. Otherwise,
 * Data must be treated as still allocated, with ignoring it being a leak.
 *
 * @param Allocator The allocator that Data was allocated from.
 * @param Data The memory to resize. If nullarr, the effect is the same as
 * AllocNew().
 * @param Size The number of bytes to resize to. If zero, the effect is the same
 * as AllocFree().
 * @param Align The minimum power-of-two alignment of the memory buffer, or
 * alloc_caps.DefaultAlign when zero. May be different than Data's original
 * alignment.
 * @return The newly resized memory.
 * @retval nullarr Size is zero.
 * @retval nullarr Not enough memory could be acquired.
 */
nodiscard() api(util) array
AllocResize(allocator Allocator, array Data, usize Size, usize Align);

/**
 * @brief Frees an allocated block of memory.
 *
 * Data must not be used afterward, and to help avoid bugs, should usually be
 * set to nullarr. Data must have been allocated by Allocator.
 *
 * @see #ALLOC_FREE
 *
 * @param Allocator The allocator that Data was allocated from.
 * @param Data The memory to free. This function is a no-op if nullarr.
 */
api(util) void AllocFree(allocator Allocator, array Data);

/**
 * @brief Pushes a new frame onto the allocator's stack.
 *
 * If supported, all allocations made after the frame will be freed by a
 * corresponding AllocPop(). Frames may be nested. If the allocator is
 * multithreaded, pushing any frame will lock it to the current thread until all
 * frames are popped.
 *
 * Allocator frames are opaque and allocator-defined. Do not attempt to pop a
 * frame that was not returned by the same allocator's AllocPush(). Do not use
 * Frame, or any allocated data or frames after it, after AllocPop().
 *
 * @param Allocator The allocator to push a frame to.
 * @return The frame that was pushed.
 * @retval nullptr Not enough memory could be acquired.
 * @retval nullptr Allocator does not support #ALLOC_PUSH.
 */
nodiscard() api(util) alloc_frame * nullable AllocPush(allocator Allocator);

/**
 * @brief Frees a frame from the allocator's stack.
 *
 * See AllocPush() for details.
 *
 * @see #ALLOC_POP
 *
 * @param Allocator The allocator to pop from.
 * @param Frame The frame that was pushed.
 */
api(util) void AllocPop(allocator Allocator, alloc_frame * nullable Frame);

/**
 * @brief Frees everything from an allocator.
 *
 * Be careful when calling this on a multithreaded allocator, as it will free
 * all allocations on all threads.
 *
 * @param Allocator The allocator to reset.
 */
api(util) void AllocReset(allocator Allocator);

/**
 * @brief Destroys an allocator.
 *
 * Be careful when calling this on a multithreaded allocator, as it will
 * invalidate all allocations from this allocator immediately. Do not use this
 * allocator after destruction.
 *
 * @param Allocator The allocator to destroy.
 */
api(util) void AllocDestroy(allocator Allocator);

/**
 * @brief Queries whether an allocator owns a block of memory.
 *
 * @param Allocator The allocator to query.
 * @param Data The data to check ownership on.
 * @retval true Allocator owns Data.
 * @retval false Allocator does not own Data.
 * @retval false Allocator does not support #ALLOC_OWNS.
 */
nodiscard() api(util) bool AllocOwns(allocator Allocator, array Data);

/**
 * @brief Queries run-time statistics about the allocator.
 *
 * @param Allocator The allocator to query.
 * @returns The allocator's statistics.
 */
nodiscard() api(util) alloc_stats AllocStats(allocator Allocator);

/**
 * @brief Hints to return free memory to the backing allocator.
 *
 * The allocator may choose to do nothing even if it supports this op.
 *
 * @param Allocator The allocator to trim.
 */
api(util) void AllocTrim(allocator Allocator);

/**
 * @brief Allocates a new block of memory from context.Allocator.
 *
 * See AllocNew() for details.
 *
 * @param Size The number of bytes to allocate.
 * @return The allocated data, or nullarr on error.
 */
nodiscard() api(util) array Alloc(usize Size);

/**
 * @brief Allocates an explicitly-aligned block of memory from
 * context.Allocator.
 *
 * See AllocNew() for details.
 *
 * @param Size The number of bytes to allocate.
 * @param Align The minimum power-of-two alignment of the allocated data, or
 * zero for alloc_caps.DefaultAlign.
 * @return The allocated data, or nullarr on error.
 */
nodiscard() api(util) array AllocAligned(usize Size, usize Align);

/**
 * @brief Allocate a new object.
 *
 * @param Name The name of the object to allocate.
 */
#define AllocT(Name) AllocAligned(sizeof(*Name), alignof(typeof(*Name))).Data

/**
 * @brief Allocate and initialize a new object.
 *
 * @param Type The type of object to allocate.
 * @param ... The contents of a compound initializer.
 */
#define New(Type, ...)                                  \
	(Type *) GuardedCopy(                               \
		AllocAligned(sizeof(Type), alignof(Type)).Data, \
		&(Type) {__VA_ARGS__},                          \
		sizeof(Type)                                    \
	)

/**
 * @brief Allocate and initialize a new object.
 *
 * @param Name The name of the object to allocate.
 * @param ... The contents of a compound initializer.
 */
#define NewT(Name, ...) New(typeof(*Name), __VA_ARGS__)

/**
 * @brief Reallocates an existing block of memory with a new size.
 *
 * Data must have been allocated from context.Allocator. See AllocResize() for
 * details.
 *
 * @param Data A pointer to the data to resize.
 * @param Size The number of bytes to resize to.
 * @return Whether Data was successfully resized.
 */
api(util) bool Realloc(array * nonnull Data, usize Size);

/**
 * @brief Reallocates an existing block of memory with a new size and alignment.
 *
 * Data must have been allocated from context.Allocator. See AllocResize() for
 * details.
 *
 * @param Data A pointer to the data to resize.
 * @param Size The number of bytes to resize to.
 * @param Align The minimum power-of-two alignment of the resized data, or zero
 * for alloc_caps.DefaultAlign.
 * @return Whether Data was successfully resized.
 */
api(util) bool ReallocAligned(array * nonnull Data, usize Size, usize Align);

/**
 * @brief Frees an allocated block of memory.
 *
 * Data must have been allocated from context.Allocator. See AllocFree() for
 * details.
 *
 * @param Data A pointer to the data to free.
 */
api(util) void Free(array * nonnull Data);

/**
 * @brief Free an allocated object.
 *
 * @param Name The name of the object to free.
 */
#define FreeT(Name) Free(&ArrayT(Name))

/**
 * @brief Allocates a new block of memory from context.TempAllocator.
 * @copydetails Alloc
 */
nodiscard() api(util) array AllocTemp(usize Size);

/**
 * @brief Allocates an explicitly-aligned block of memory from
 * context.TempAllocator.
 * @copydetails AllocAligned
 */
nodiscard() api(util) array AllocTempAligned(usize Size, usize Align);

/**
 * @brief Pushes a new frame to context.TempAllocator.
 * @return The pushed frame.
 */
nodiscard() api(util) alloc_frame * nullable PushTemp();

/**
 * @brief Pops a frame from context.TempAllocator.
 * @param Frame The frame to pop.
 */
api(util) void PopTemp(alloc_frame * nullable * nonnull Frame);

/** Resets context.TempAllocator. */
api(util) void ResetTemp();

/**
 * @brief Manages a new temp frame for the following block.
 *
 * The frame is pushed onto context.TempAllocator. Note that `break` and
 * `continue` will be consumed by the hidden for-loop rather than applying to
 * any outer blocks.
 *
 * @see PushTemp(), PopTemp()
 *
 * @param ... The name of the pushed frame, or empty for a generated one.
 */

#define TEMP_FRAME(...)                                            \
	TEMP_FRAME_(__VA_OPT__(__VA_ARGS__, ) UNIQUE_NAME(TEMP_FRAME))
#define TEMP_FRAME_(Name, ...) TEMP_FRAME__(Name)
#define TEMP_FRAME__(Name)                                                 \
	for (                                                                  \
		alloc_frame * Name cleanup(PopTemp) = PushTemp(), *Name##_ = Name; \
		Name##_;                                                           \
		Name##_ = nullptr                                                  \
	)

/**
 * @brief Creates a fixed-size allocator from an array.
 *
 * This allocator is extremely minimal, only supporting a bump-style AllocNew()
 * until it runs out of capacity. This is useful to pass into a composable
 * allocator, to allow it to be backed by a fixed-size array.
 *
 * @param Array The array to use as backing.
 * @param[out] Metadata The allocator's metadata. If null, the metadata will be
 * stored at the top of Array. Must outlive the returned allocator.
 * @result The new allocator.
 */
api(util) allocator
CreateFixedAllocator(array Array, fixed_alloc * nullable Metadata);

/**
 * @brief Creates a new bump allocator.
 *
 * @param Backing The backing allocator to request new blocks from.
 * @param InitialCapacity The base capacity of the allocator. Additional
 * capacity will be requested from Backing as needed. If 0, it will default to a
 * reasonable size.
 * @param DefaultAlign The default allocation alignment when not explicitly
 * specified. If 0, it will default to 2 times the operating system's data word
 * alignment.
 * @return The new allocator.
 */
api(util) allocator CreateBumpAllocator(
	allocator Backing,
	usize	  InitialCapacity,
	usize	  DefaultAlign
);

/**
 * @brief Creates a new TLSF allocator.
 *
 * Based on the paper at
 * http://www.gii.upv.es/tlsf/files/papers/ecrts04_tlsf.pdf by Masmano et al.
 *
 * @param Backing The backing allocator to request new blocks from.
 * @param InitialCapacity The base capacity of the allocator. Additional
 * capacity will be requested as needed.
 * @param DefaultAlign The default allocation alignment when not explicitly
 * specified. If 0, it will default to 2 times the operating system's data word
 * alignment.
 * @return The new allocator.
 */
api(util) allocator CreateTlsfAllocator(
	allocator Backing,
	usize	  InitialCapacity,
	usize	  DefaultAlign
);

/** @} */
