/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <os.h>
#include <shared.h>
#include <util/intrin.h>

extern void (* const nonnull __preinit_array_start[])();
extern void (* const nonnull __preinit_array_end[])();
extern void (* const nonnull __init_array_start[])();
extern void (* const nonnull __init_array_end[])();
extern void (* const nonnull __fini_array_start[])();
extern void (* const nonnull __fini_array_end[])();

os_state G_Os;

void * nullable
OsAlloc(usize Size)
{
	return LinuxMMap(
		nullptr,
		Size,
		LINUX_PROT_READ | LINUX_PROT_WRITE,
		LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS,
		-1,
		0
	);
}

void
OsFree(void * nonnull Base, usize Size)
{ LinuxMUnmap(Base, Size); }

pure usize
GetPageSize()
{ return G_Os.PageSize; }

bool
CreateMutex(mutex_handle * nonnull MutexOut)
{
	*MutexOut = (mutex_handle){};
	return true;
}

void
LockMutex(mutex_handle * nonnull Mutex)
{
	atomic u32 *Value = &Mutex->Value;

	u32 OldValue = 0;
	if (AtomicCompareExchange(Value, &OldValue, 1)) return;

	while (1) {
		if (AtomicCompareExchange(Value, &OldValue, 2)) return;
		OldValue = 1;
		if (AtomicCompareExchange(Value, &OldValue, 2))
			LinuxFutex(Value, LINUX_FUTEX_WAIT, 2, nullptr, nullptr, 0);
	}
}

void
UnlockMutex(mutex_handle * nonnull Mutex)
{
	atomic u32 *Value = &Mutex->Value;
	if (AtomicExchange(Value, 0) == 2)
		LinuxFutex(Value, LINUX_FUTEX_WAKE, 1, NULL, NULL, 0);
}

void
DestroyMutex(unused mutex_handle * nonnull Mutex)
{ }

void
OsInit()
{
	void (* const nonnull *Init)() = __init_array_start;
	while (Init < __init_array_end) (*Init++)();
}

void
OsExit(s32 Code)
{
	void (* const nonnull *Fini)() = __fini_array_start;
	while (Fini < __fini_array_end) (*Fini++)();

	LinuxExitGroup(Code);
	while (1);
}

section(.preinit_array) static void
PreInit(s32 ArgCount, char **Args, char **Env)
{
	G_Os.ArgCount = ArgCount;
	G_Os.Args	  = Args;
	G_Os.Env	  = Env;
	for (; G_Os.Env[G_Os.EnvCount]; G_Os.EnvCount++);
	G_Os.Aux = (void *) (G_Os.Env + G_Os.EnvCount + 1);
	for (;; G_Os.AuxCount++) {
		elf_auxv Aux = G_Os.Aux[G_Os.AuxCount];
		switch (Aux.Type) {
			case ELF_AT_NULL  : break;
			case ELF_AT_PAGESZ: G_Os.PageSize = Aux.Val;
		}
	}
}
