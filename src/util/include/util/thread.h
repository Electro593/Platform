/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/**
 * @defgroup util_thread thread
 * @ingroup util
 * @brief Multithreading and locking utilities.
 *
 * @{
 */

#pragma once

#include <os.h>
#include <shared.h>
#include <util/alloc.h>
#include <util/context.h>
#include <util/memory.h>

/** A wrapped thread with context. */
typedef struct thread {
	/** The raw OS thread handle. */
	os_thread_handle * nonnull Handle;

	/** The thread's base context. */
	context Context;

	/** The temp allocator that was created alongside the thread. */
	allocator Temp;

	/** The function to run on the new thread. */
	s32 (*Callback)(void *UserData);

	/** User-specific data to be passed into Callback. */
	void *UserData;
} thread;

/**
 * @brief Creates a new thread with context.
 *
 * @param Callback The function to run on the new thread.
 * @param UserParam Data to pass to Callback.
 * @return The created thread, or nullptr on failure.
 */
exported thread * nullable CreateThread(
	heap *Heap,
	s32 (* nonnull Callback)(void * nullable UserParam),
	void * nullable UserParam
);

/**
 * @brief Joins and destroys the given thread.
 *
 * This will make the current thread sleep until Thread exits.
 *
 * @param Thread The thread to join with.
 * @return The exit code returned by Thread.
 */
exported s32 JoinThread(thread * nullable Thread);

typedef os_mutex_handle mutex_handle;

#define CreateMutex	 CreateOsMutex
#define LockMutex	 LockOsMutex
#define UnlockMutex	 UnlockOsMutex
#define DestroyMutex DestroyOsMutex

/** @} */
