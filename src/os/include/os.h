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

typedef struct os_thread_handle os_thread_handle;

#ifdef _LINUX

	#include "../linux/elf.h"	 // IWYU pragma: export
	#include "../linux/linux.h"	 // IWYU pragma: export

typedef struct os_state {
	s32 ArgCount;
	s32 EnvCount;
	s32 AuxCount;
	s32 PageSize;

	char	**Args;
	char	**Env;
	elf_auxv *Aux;

	void (* const nonnull * nonnull FiniArrayStart)();
	void (* const nonnull * nonnull FiniArrayEnd)();
	usize FiniArrayCount;
} os_state;

typedef struct mutex_handle {
	atomic u32 Value;
} mutex_handle;

#else

	#include "../windows/windows.h"	 // IWYU pragma: export

typedef struct os_state {
	windows_teb * nonnull Teb;
} os_state;

typedef struct mutex_handle {
	void * nonnull Handle;
} mutex_handle;

#endif

[[gnu::malloc, clang::ownership_returns(os, 1)]]
exported void * nullable OsAlloc(usize Size);
[[clang::ownership_takes(os, 1)]] exported void
OsFree(void * nonnull Data, usize Size);

pure exported usize GetPageSize();

exported bool CreateMutex(mutex_handle * nonnull MutexOut);
exported void LockMutex(mutex_handle * nonnull Mutex);
exported void UnlockMutex(mutex_handle * nonnull Mutex);
exported void DestroyMutex(mutex_handle * nonnull Mutex);

exported os_thread_handle * nullable
CreateOsThread(s32 (*Callback)(void * nullable Data), void * nullable Data);
pure exported s32 GetOsThreadId();
exported s32 JoinOsThread(os_thread_handle * nonnull Thread);

exported void OsInit();
noreturn exported void OsExit(s32 Code);

exported extern os_state G_Os;
