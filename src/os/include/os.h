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

typedef struct os_mutex_handle {
	atomic u32 Value;
} os_mutex_handle;

#else

	#include "../windows/windows.h"	 // IWYU pragma: export

typedef struct os_state {
	windows_teb * nonnull Teb;
} os_state;

typedef struct os_mutex_handle {
	void * nonnull Handle;
} os_mutex_handle;

#endif

exported void * nullable OsAlloc(usize Size);
exported void OsFree(void * nonnull Data, usize Size);

pure exported usize GetPageSize();

exported bool CreateOsMutex(os_mutex_handle * nonnull MutexOut);
exported void LockOsMutex(os_mutex_handle * nonnull Mutex);
exported void UnlockOsMutex(os_mutex_handle * nonnull Mutex);
exported void DestroyOsMutex(os_mutex_handle * nonnull Mutex);

exported os_thread_handle * nullable
CreateOsThread(s32 (*Callback)(void * nullable Data), void * nullable Data);
pure exported s32 GetOsThreadId();
exported s32 JoinOsThread(os_thread_handle * nonnull Thread);
noreturn exported void ExitOsThread(s32 Code);

exported void OsInit();
noreturn exported void OsExit(s32 Code);

exported extern os_state G_Os;
