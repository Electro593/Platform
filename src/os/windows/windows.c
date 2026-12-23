/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <shared.h>
#include <windows.h>

void * nullable
OsAlloc(usize Size)
{
	vptr MemoryBlock =
		Win32_VirtualAlloc(0, Size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	Assert(MemoryBlock);
	return MemoryBlock;
}

void
OsFree(void * nonnull Base, unused usize Size)
{ Win32_VirtualFree(Base, 0, MEM_RELEASE); }
