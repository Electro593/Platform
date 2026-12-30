/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#ifndef _WINDOWS
	#undef _LINUX
	#define _WINDOWS
#endif

#include <os.h>
#include <os/windows.h>
#include <shared.h>

os_state G_Os;

#define X(N, R, ...) R (* nullable Windows##N)(__VA_ARGS__);
WINDOWS_KERNEL32_IMPORTS(X)
#undef X

#define X(M, R, N, ...) R (* nullable Windows##N)(__VA_ARGS__);
WINDOWS_IMPORTS(X)
#undef X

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

pure usize
GetPageSize()
{ return 4096; }

bool
CreateOsMutex(os_mutex_handle * nonnull MutexOut)
{
	auto Handle = WindowsCreateMutexW(nullptr, false, nullptr);
	if (Handle) MutexOut->Handle = (void *) Handle;
	return Handle;
}

void
LockOsMutex(os_mutex_handle * nonnull Mutex)
{ WindowsWaitForSingleObject(Mutex->Handle, WINDOWS_INFINITE); }

void
UnlockOsMutex(os_mutex_handle * nonnull Mutex)
{ WindowsReleaseMutex(Mutex->Handle); }

void
DestroyOsMutex(os_mutex_handle * nonnull Mutex)
{ WindowsCloseHandle(Mutex->Handle); }

os_thread_handle * nullable
CreateOsThread(s32 (*Callback)(void * nullable Data), void * nullable Data)
{ return WindowsCreateThread(nullptr, 0, (void *) Callback, Data, 0, nullptr); }

pure s32
GetOsThreadId()
{ return WindowsGetCurrentThreadId(); }

s32
JoinOsThread(os_thread_handle * nonnull Thread)
{
	windows_dword Result = 0;
	windows_wait  Wait	 = WindowsWaitForSingleObject(Thread, WINDOWS_INFINITE);
	if (Wait == WINDOWS_WAIT_OBJECT_0)
		WindowsGetExitCodeThread(Thread, &Result);
	WindowsCloseHandle(Thread);
	Thread = nullptr;
	return (s32) Result;
}

void
ExitOsThread(s32 Code)
{
	WindowsExitThread(Code);
	while (1);
}

extern usize __readgsqword(unsigned long Offset);

[[gnu::__section__(".CRT$XCA")]]
void (* const __xc_a[0])();
[[gnu::__section__(".CRT$XCZ")]]
void (* const __xc_z[0])();
[[gnu::__section__(".CRT$XTA")]]
void (* const __xt_a[0])();
[[gnu::__section__(".CRT$XTZ")]]
void (* const __xt_z[0])();

void
OsInit()
{
#if IS_X86
	windows_teb * nonnull TEB = (void *) __readgsqword(0x30);
#endif

	windows_list_entry *Entry = TEB->PEB->Ldr->MemoryOrderList.Next;
	Entry					  = Entry->Next->Next;
	windows_ldr_data_table_entry *TableEntry =
		(windows_ldr_data_table_entry *) ((u08 *) Entry
										  - OFFSET_OF(
											  windows_ldr_data_table_entry,
											  MemoryOrderLinks
										  ));

	windows_module Kernel32 = TableEntry->DllBase;

	windows_image_dos_header *DOSHeader = (windows_image_dos_header *) Kernel32;
	windows_image_nt_headers *NTHeaders =
		(windows_image_nt_headers *) ((u08 *) DOSHeader + DOSHeader->e_lfanew);
	windows_image_export_directory *ExportDirectory =
		(windows_image_export_directory *) ((u08 *) DOSHeader
											+ NTHeaders->OptionalHeader
												  .ExportTable.VirtualAddress);
	u32 *ExportNameTable =
		(u32 *) ((u08 *) DOSHeader + ExportDirectory->AddressOfNames);
	u16 *ExportOrdinalTable =
		(u16 *) ((u08 *) DOSHeader + ExportDirectory->AddressOfNameOrdinals);
	u32 *ExportAddressTable =
		(u32 *) ((u08 *) DOSHeader + ExportDirectory->AddressOfFunctions);

	u32 Index;
	u32 Low	 = 0;
	u32 High = ExportDirectory->NumberOfNames - 1;
	while (TRUE) {
		Index	  = (High + Low) / 2;
		c08 *Goal = "GetProcAddress";
		c08 *Curr = (c08 *) ((u08 *) DOSHeader + ExportNameTable[Index]);

		while (*Goal && *Curr && *Goal == *Curr) {
			Goal++;
			Curr++;
		}

		if (*Goal == *Curr) break;
		if (*Goal > *Curr) Low = Index;
		else High = Index;
	}

	u16 GetProcAddressOrdinal = ExportOrdinalTable[Index];
	u32 GetProcAddressRVA	  = ExportAddressTable[GetProcAddressOrdinal];
	WindowsGetProcAddress = (void *) ((u08 *) DOSHeader + GetProcAddressRVA);

	WindowsLoadLibraryW =
		(void *) WindowsGetProcAddress(Kernel32, "LoadLibraryA");
	windows_module Gdi32   = WindowsLoadLibraryW(L"gdi32.dll");
	windows_module User32  = WindowsLoadLibraryW(L"user32.dll");
	windows_module Shell32 = WindowsLoadLibraryW(L"shell32.dll");

	windows_module Module = Kernel32;
#define X(N, R, ...) Windows##N = (void *) WindowsGetProcAddress(Module, #N);
	WINDOWS_KERNEL32_IMPORTS(X)
#undef X

#define X(M, R, N, ...) Windows##N = (void *) WindowsGetProcAddress(M, #N);
	WINDOWS_IMPORTS(X)
#undef X

	auto Init = __xc_a;
	while (Init < __xc_z) {
		if (*Init) (*Init)();
		Init++;
	}
}

void
OsExit(s32 ExitCode)
{
	auto Fini = __xt_z;
	while (Fini > __xt_a) {
		Fini--;
		if (*Fini) (*Fini)();
	}

	WindowsExitProcess(ExitCode);
	while (1);
}
