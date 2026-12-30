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

	#include "os/linux/elf.h"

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

	#include "os/windows.h"

typedef struct os_state {
	windows_teb * nonnull Teb;
} os_state;

typedef struct os_mutex_handle {
	void * nonnull Handle;
} os_mutex_handle;

#endif

api(os) void * nullable OsAlloc(usize Size);
api(os) void OsFree(void * nonnull Data, usize Size);

pure api(os)
usize GetPageSize();

api(os) bool CreateOsMutex(os_mutex_handle * nonnull MutexOut);
api(os) void LockOsMutex(os_mutex_handle * nonnull Mutex);
api(os) void UnlockOsMutex(os_mutex_handle * nonnull Mutex);
api(os) void DestroyOsMutex(os_mutex_handle * nonnull Mutex);

api(os) os_thread_handle * nullable
CreateOsThread(s32 (*Callback)(void * nullable Data), void * nullable Data);
pure api(os)
s32 GetOsThreadId();
api(os) s32 JoinOsThread(os_thread_handle * nonnull Thread);
noreturn api(os) void ExitOsThread(s32 Code);

api(os) void OsInit();
noreturn api(os) void OsExit(s32 Code);

api(os) extern os_state G_Os;
