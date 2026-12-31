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
#include <util/alloc.h>
#include <util/array.h>
#include <util/os/mem.h>
#include <util/scalar.h>
#include <util/string.h>

#if defined(_LINUX)
	#include <os/linux.h>

usize
GetPageSize()
{ return G_Os.PageSize; }

static array
OsAllocNew(usize Size, usize Align)
{
	usize PageSize = GetPageSize();

	Align = RaiseToPow2(Align);
	if (Align < PageSize) Align = PageSize;
	usize AllocSize = ALIGN_UP(Size, Align) + Align - PageSize;

	auto Base = LinuxMMap(
		nullptr,
		AllocSize,
		LINUX_PROT_READ | LINUX_PROT_WRITE,
		LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS,
		-1,
		0
	);
	if ((usize) Base >= (usize) -LINUX_MAX_ERRNO) return nullarr;

	auto Data = (void * nullable) ALIGN_UP((usize) Base, Align);
	if ((usize) Base < (usize) Data)
		LinuxMUnmap(Base, (usize) Data - (usize) Base);

	return LArray(Size, Data);
}

static void
OsAllocFree(array Data)
{
	if (Data.Data) LinuxMUnmap(Data.Data, ALIGN_UP(Data.Size, GetPageSize()));
}
#elif defined(_WINDOWS)
	#include <os/windows.h>

usize
GetPageSize()
{
	windows_system_info SystemInfo;
	WindowsGetSystemInfo(&SystemInfo);
	return SystemInfo.PageSize;
}

static array
OsAllocNew(usize Size, usize Align)
{ return nullarr; }

static void
OsAllocFree(array Data)
{
	if (Data.Data) WindowsVirtualFree(Data.Data, 0, WINDOWS_MEM_RELEASE);
}
#endif

static array
OsAllocProc(
	unused void * nullable AllocData,
	alloc_op			   Op,
	array				   Data,
	usize				   Size,
	usize				   Align
)
{
	switch (Op) {
		case ALLOC_NEW : return OsAllocNew(Size, Align);
		case ALLOC_FREE: OsAllocFree(Data); return nullarr;
		case ALLOC_CAPS:
			ArrayCopy(
				Data,
				ArrayT(&((alloc_caps){
					true,
					false,
					ALLOC_NEW | ALLOC_FREE | ALLOC_CAPS,
					GetPageSize(),
					GetPageSize(),
					USIZE_MAX,
					STR("os allocator")
				}))
			);
			return nullarr;

		default: return nullarr;
	}
}

pure allocator
GetOsAllocator()
{ return (allocator){nullptr, OsAllocProc}; }
