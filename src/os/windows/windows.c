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
#include <windows.h>

void * nullable
OsAlloc(usize Size)
{
	return WindowsVirtualAlloc(
		0,
		Size,
		WINDOWS_MEM_COMMIT | WINDOWS_MEM_RESERVE,
		WINDOWS_PAGE_READWRITE
	);
}

void
OsFree(void * nonnull Base, unused usize Size)
{ WindowsVirtualFree(Base, 0, WINDOWS_MEM_RELEASE); }
