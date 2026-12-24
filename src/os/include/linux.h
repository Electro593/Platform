/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <os/linux/elf.h>
#include <shared.h>

#if defined(X64)
	#include "../linux/linux.x64.h"	   // IWYU pragma: export
	#include "../linux/syscall.x64.h"  // IWYU pragma: export
#endif

#ifndef _USE_LOADER
typedef usize					  linux_pthread;
typedef struct linux_pthread_attr linux_pthread_attr;
extern void *dlopen(const char *Path, linux_rtld Flags);
extern void *dlsym(void *Handle, const char *Symbol);
extern const char *dlerror(void);
extern s32 dlclose(void *Handle);
extern s32 pthread_create(
	linux_pthread * restrict Thread,
	const linux_pthread_attr * restrict Attr,
	void *(*StartRoutine)(void *),
	void * restrict Arg
);
extern s32 pthread_join(linux_pthread Thread, void **Retval);
#endif

struct os_state {
	s32 ArgCount;
	s32 EnvCount;
	s32 AuxCount;
	s32 PageSize;

	char	**Args;
	char	**Env;
	elf_auxv *Aux;
};

#define X(Id, N, R, ...) exported R Linux##N(__VA_ARGS__);
LINUX_SYSCALLS(X)
#undef X
