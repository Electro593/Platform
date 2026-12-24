/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <linux.h>
#include <os.h>
#include <os/linux/elf.h>
#include <shared.h>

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
GetOsPageSize()
{ return G_Os.PageSize; }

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

section(preinit_array) static void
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
