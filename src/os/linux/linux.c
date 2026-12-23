/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <linux.h>
#include <shared.h>

void * nullable
OsAlloc(usize Size)
{
	return LinuxMMap(
		nullptr,
		Size,
		SYS_PROT_READ | SYS_PROT_WRITE,
		SYS_MAP_PRIVATE | SYS_MAP_ANONYMOUS,
		-1,
		0
	);
}

void
OsFree(void * nonnull Base, usize Size)
{ LinuxMUnmap(Base, Size); }
