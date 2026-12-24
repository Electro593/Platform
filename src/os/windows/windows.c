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

os_state G_Os;

#define X(M, N, R, ...) R (* nullable Windows##N)(__VA_ARGS__);
WINDOWS_IMPORTS_(X)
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
GetOsPageSize()
{ return 4096; }

void
OsInit()
{
#if IS_X86
	windows_teb *TEB = (void *) __readgsqword(0x30);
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

#define X(M, R, N, ...) Windows##N = (void *) WindowsGetProcAddress(M, #N);
	WINDOWS_IMPORTS(X)
#undef X
}

void
OsExit(s32 ExitCode)
{
	WindowsExitProcess(ExitCode);
	while (1);
}
