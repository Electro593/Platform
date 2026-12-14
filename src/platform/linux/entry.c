/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "wayland.h"

#include <platform/linux/gbm.h>
#if defined(_X64)

__asm__(
	".intel_syntax noprefix									\n"
	".pushsection .text										\n"
	".global Platform_Entry									\n"
	".type Platform_Entry, @function						\n"
	"Platform_Entry:										\n"
	"	xor  rbp, rbp										\n"
	"	mov  rdi, [rsp]										\n"
	"	lea  rsi, [rsp + 8]									\n"
	"	lea  rdx, [rsp + rdi * 8 + 16]						\n"
	"	call Platform_CEntry								\n"
	"	ud2													\n"
	".size Platform_Entry, . - Platform_Entry				\n"
	"														\n"
	".global Platform_ThreadThunk							\n"
	".hidden Platform_ThreadThunk							\n"
	".type Platform_ThreadThunk, @function					\n"
	"Platform_ThreadThunk:									\n"
	"	add  rsp, 8											\n"
	"	pop  rdi											\n"
	"	pop  rax											\n"
	"	mov  rbp, rsp										\n"
	"	call [rax]											\n"
	"	mov  rdi, rax										\n"
	"	call Sys_Exit										\n"
	"	ud2													\n"
	".size Platform_ThreadThunk, . - Platform_ThreadThunk	\n"
	".popsection											\n"
	".att_syntax prefix										\n"
);

#endif

#include <platform/linux.h>
#include <platform/linux/egl.h>
#include <platform/opengl.h>
#include <platform/platform.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/set.h>
#include <util/string.h>

platform_state _G;

extern s32 Platform_ThreadThunk(void);

#define CHECK(Status) ((ssize) (Status) >= 0 || (ssize) (Status) < -4096)

#if defined(_DEBUG)
	#define VALIDATE(Result, ErrorMessage)       \
		do {                                     \
			ssize Status = (ssize) Result;       \
			Assert(CHECK(Status), ErrorMessage); \
		} while (0)
#else
	#define VALIDATE(Result, ErrorMessage)             \
		do {                                           \
			ssize Status = (ssize) Result;             \
			if (!CHECK(Status)) Platform_Exit(Status); \
		} while (0)
#endif

opengl_funcs OpenGLFuncs;

void Platform_OpenModuleBackend(platform_module *Module);
b08	 Platform_IsModuleBackendOpened(platform_module *Module);

opengl_funcs *
Platform_LoadOpenGL(void)
{
	if (OpenGLFuncs.Initialized) return &OpenGLFuncs;

	platform_module Egl, Gbm;
	Egl.FileName = "libEGL.so";
	Gbm.FileName = "libgbm.so";

	Platform_OpenModuleBackend(&Egl);
	if (!Platform_IsModuleBackendOpened(&Egl)) {
		FPrintL("Failed to load libEGL.so!\n");
		Sys_Exit(-1);
	}

	Platform_OpenModuleBackend(&Gbm);
	if (!Platform_IsModuleBackendOpened(&Gbm)) {
		FPrintL("Failed to load gbm.so!\n");
		Sys_Exit(-1);
	}

	LoadGbm();
	LoadEgl();

#define X(N, R, ...)                                                  \
	OpenGLFuncs.OpenGL_##N = OpenGL_##N = EglGetProcAddress("gl" #N); \
	Assert(OpenGLFuncs.OpenGL_##N);
	OPENGL_FUNCS(X)
#undef X

	OpenGLFuncs.Initialized = TRUE;
	return &OpenGLFuncs;
}

bool
Platform_CreateWindow(const char * nonnull Name, u32 Width, u32 Height)
{
	Assert(OpenGLFuncs.Initialized);
	if (!_G.Display) {
		_G.Display = CreateWaylandDisplay(_G.Heap);
		if (_G.Display && OpenGLFuncs.Initialized)
			return CreateWaylandGLWindow(Name, Width, Height);
	}
	return false;
}

void
Platform_SwapBuffers(void)
{
	if (_G.Display && _G.Display->IsConnected(_G.Display)) SwapWaylandBuffers();
}

vptr
Platform_AllocateMemory(u64 Size)
{
	vptr Address = Sys_MMap(
		NULL,
		Size,
		SYS_PROT_READ | SYS_PROT_WRITE,
		SYS_MAP_PRIVATE | SYS_MAP_ANONYMOUS,
		SYS_FILE_NONE,
		0
	);
	VALIDATE(Address, "Failed to map memory");
	return Address;
}

void
Platform_FreeMemory(vptr Base, u64 Size)
{ VALIDATE(Sys_MUnmap(Base, Size), "Failed to unmap memory"); }

u64
Platform_GetFileLength(file_handle FileHandle)
{
	sys_stat Stat;
	s32		 Result = Sys_FileStat(FileHandle.FileDescriptor, &Stat);
	VALIDATE(Result, "Failed to stat the file");
	return Stat.Size;
}

b08
Platform_CreateThread(
	thread_handle *ThreadHandle,
	s32 (*Callback)(vptr UserData),
	vptr UserData
)
{
	usize MemSize  = 8 * 1024 * 1024;
	vptr  Stack	   = Platform_AllocateMemory(MemSize);
	vptr  StackTop = Stack + MemSize;

	// Make room for the tid
	StackTop	 -= sizeof(s32);
	s32 *TidLock  = StackTop;

	// Set up the call stack, aligned to 16 bytes
	StackTop = (vptr) ((usize) StackTop & ~0xFull);
#ifdef _X64
	StackTop	-= 4 * sizeof(vptr);
	vptr *Words	 = StackTop;
	Words[3]	 = Callback;			  // Popped into RAX and called
	Words[2]	 = UserData;			  // Popped into RDX, first argument
	Words[1]	 = 0;					  // Popped into RSI, second argument
	Words[0]	 = Platform_ThreadThunk;  // Clone RETs into here
#else
	#error
#endif
	sys_clone_flags Flags = SYS_CLONE_VM
						  | SYS_CLONE_FS
						  | SYS_CLONE_FILES
						  | SYS_CLONE_SIGHAND
						  | SYS_CLONE_THREAD
						  | SYS_CLONE_PARENT_SETTID
						  | SYS_CLONE_CHILD_CLEARTID
						  | SYS_CLONE_IO;

	s32 ThreadId = Sys_Clone(Flags, StackTop, TidLock, TidLock, 0);

	if (ThreadId < 0) {
		Platform_FreeMemory(Stack, MemSize);
		return FALSE;
	}

	*ThreadHandle = (thread_handle){
		.TidLock  = (atomic u32 *) TidLock,
		.ThreadId = ThreadId,
		.Stack	  = Stack,
		.MemSize  = MemSize,
	};

	return TRUE;
}

b08
Platform_JoinThread(thread_handle ThreadHandle)
{
	while (TRUE) {
		if (*ThreadHandle.TidLock == 0) break;

		s32 Result = Sys_Futex(
			ThreadHandle.TidLock,
			SYS_FUTEX_WAIT,
			ThreadHandle.ThreadId,
			NULL,
			NULL,
			0
		);

		if (Result < 0 && Result != -SYS_EAGAIN && Result != -SYS_EINTR)
			return FALSE;
	}

	Platform_FreeMemory(ThreadHandle.Stack, ThreadHandle.MemSize);
	return TRUE;
}

void
Platform_CreateMutex(mutex_handle *Mutex)
{
	Assert(Mutex);
	Mutex->Value = 0;
}

void
Platform_DestroyMutex(mutex_handle *Mutex)
{
	Assert(Mutex);
	Assert(!Mutex->Value);
}

void
Platform_LockMutex(mutex_handle *Mutex)
{
	Assert(Mutex);
	atomic u32 *Value = &Mutex->Value;

	// If it's unlocked, lock it and return.
	s32 OldValue = Intrin_CompareExchange32(Value, 0, 1);
	if (OldValue == 0) return;

	while (1) {
		// Try again, but mark it contested if we succeed.
		OldValue = Intrin_CompareExchange32(Value, 0, 2);
		if (OldValue == 0) break;

		// Attempt to set it to contested. If it was unlocked between then and
		// now, go back and attempt to re-lock it.
		OldValue = Intrin_CompareExchange32(Value, 1, 2);
		if (OldValue == 0) continue;

		// The lock is contested, so we'll sleep on it. If it was unlocked (and
		// potentially re-locked) between then and now, futex will return EAGAIN
		// immediately and we'll try again. Otherwise, we'll sleep until WAKE is
		// signalled, at which point we'll try again.
		s32 Result = Sys_Futex(Value, SYS_FUTEX_WAIT, 2, NULL, NULL, 0);
		if (Result < 0) Assert(Result == -SYS_EAGAIN || Result == -SYS_EINTR);
	}
}

void
Platform_UnlockMutex(mutex_handle *Mutex)
{
	Assert(Mutex);
	atomic u32 *Value = &Mutex->Value;

	// Unlock the mutex.
	s32 OldValue = Intrin_Exchange32(Value, 0);
	Assert(OldValue != 0);

	// If it was contended, wake up a sleeping thread that was waiting on it.
	if (OldValue == 2) Sys_Futex(Value, SYS_FUTEX_WAKE, 1, NULL, NULL, 0);
}

b08
Platform_OpenFile(file_handle *FileHandle, c08 *FileName, file_mode OpenMode)
{
	sys_open_flags Flags = 0;
	sys_open_mode  Mode	 = 0;

	// TODO Append is incorrect, need to handle offsets better with win32

	if ((OpenMode & FILE_READ) && (OpenMode & FILE_WRITE))
		Flags |= SYS_OPEN_READWRITE;
	else if (OpenMode & FILE_READ) Flags |= SYS_OPEN_READONLY;
	else if (OpenMode & FILE_WRITE) Flags |= SYS_OPEN_WRITEONLY;
	else return FALSE;

	if (OpenMode & FILE_CREATE) {
		Flags |= SYS_OPEN_CREATE;
		Mode  |= SYS_CREATE_USER_READ
			   | SYS_CREATE_USER_WRITE
			   | SYS_CREATE_GROUP_READ
			   | SYS_CREATE_GROUP_WRITE
			   | SYS_CREATE_OTHERS_READ
			   | SYS_CREATE_OTHERS_WRITE;
	}

	if ((OpenMode & FILE_APPEND) == FILE_APPEND) Flags |= SYS_OPEN_APPEND;
	if ((OpenMode & FILE_CLEAR) == FILE_CLEAR) Flags |= SYS_OPEN_TRUNCATE;

	s32 FD		= Sys_Open(FileName, Flags, Mode);
	b08 Success = CHECK(FD);

	FileHandle->FileDescriptor = Success ? FD : SYS_FILE_NONE;

	return Success;
}

u64
Platform_ReadFile(file_handle FileHandle, vptr Dest, u64 Length, u64 Offset)
{
	if (Offset != (usize) -1)
		VALIDATE(
			Sys_Seek(FileHandle.FileDescriptor, Offset, SYS_SEEK_BEGINNING),
			"Failed to seek file"
		);
	s64 BytesRead = Sys_Read(FileHandle.FileDescriptor, Dest, Length);
	VALIDATE(BytesRead, "Failed to read file");
	return BytesRead;
}

u64
Platform_WriteFile(file_handle FileHandle, vptr Src, u64 Length, u64 Offset)
{
	if (Offset != (usize) -1)
		VALIDATE(
			Sys_Seek(FileHandle.FileDescriptor, Offset, SYS_SEEK_BEGINNING),
			"Failed to seek file"
		);
	s64 BytesWritten = Sys_Write(FileHandle.FileDescriptor, Src, Length);
	VALIDATE(BytesWritten, "Failed to write file");
	return BytesWritten;
}

void
Platform_WriteConsole(string Message)
{
	VALIDATE(
		Sys_Write(SYS_FILE_OUT, Message.Text, Message.Length),
		"Failed to write to stdout"
	);
}

void
Platform_WriteError(string Message, u32 Exit)
{
	// Can't validate here since Assert calls this
	Sys_Write(SYS_FILE_ERR, Message.Text, Message.Length);
	if (Exit) Platform_Exit(Exit);
}

void
Platform_CloseFile(file_handle FileHandle)
{ VALIDATE(Sys_Close(FileHandle.FileDescriptor), "Failed to close the file"); }

b08
Platform_GetFileTime(
	c08		 *FileName,
	datetime *CreationTime,
	datetime *LastAccessTime,
	datetime *LastWriteTime
)
{
	sys_statx Stat;

	file_handle FileHandle;
	if (!Platform_OpenFile(&FileHandle, FileName, FILE_READ)) return FALSE;

	sys_statx_mask_flags MaskFlags = 0;
	if (CreationTime) MaskFlags |= SYS_STATX_MASK_BTIME;
	if (LastAccessTime) MaskFlags |= SYS_STATX_MASK_ATIME;
	if (LastWriteTime) MaskFlags |= SYS_STATX_MASK_MTIME;

	s32 Result = Sys_StatX(
		FileHandle.FileDescriptor,
		"",
		SYS_STATX_FLAG_EMPTY_PATH,
		MaskFlags,
		&Stat
	);
	Platform_CloseFile(FileHandle);
	if (Result < 0) return FALSE;
	if ((Stat.Mask & MaskFlags) != MaskFlags) return FALSE;

	if (CreationTime) CreationTime->Value = Stat.CreationTime;
	if (LastAccessTime) LastAccessTime->Value = Stat.LastAccessTime;
	if (LastWriteTime) LastWriteTime->Value = Stat.LastWriteTime;

	return TRUE;
}

usize
Platform_GetPageSize(void)
{ return _G.PageSize; }

timestamp
Platform_GetTimestamp(void)
{
	timestamp Timestamp;
	Sys_GetClockTime(SYS_CLOCK_MONOTONIC, &Timestamp.Value);
	return Timestamp;
}

r64
Platform_GetSecondsElapsed(timestamp From, timestamp To)
{
	r64 DeltaSeconds = (r64) To.Value.Seconds - From.Value.Seconds;
	r64 DeltaNano	 = (r64) To.Value.Nano - From.Value.Nano;

	return DeltaSeconds + DeltaNano / 1000000000;
}

void
Platform_SetProcEnvParam(string Key, string Value)
{ /* Nothing to do here */
	(void) Key, (void) Value;
}

s08
Platform_CmpFileTime(datetime A, datetime B)
{
	if (A.Value.Seconds < B.Value.Seconds) return LESS;
	if (A.Value.Seconds > B.Value.Seconds) return GREATER;
	if (A.Value.Nanoseconds < B.Value.Nanoseconds) return LESS;
	if (A.Value.Nanoseconds > B.Value.Nanoseconds) return GREATER;
	return EQUAL;
}

void
Platform_GetProcAddress(platform_module *Module, c08 *Name, vptr *ProcOut)
{
#ifdef _USE_LOADER
	*ProcOut = Loader_GetSymbol(Module->ELF, Name);
#else
	*ProcOut = dlsym(Module->ELF, Name);
#endif
}

s32
Platform_GetThreadId(thread_handle *ThreadHandle)
{
	if (ThreadHandle) return ThreadHandle->ThreadId;
	return Sys_GetTid();
}

b08
Platform_IsModuleBackendOpened(platform_module *Module)
{ return Module->ELF != NULL; }

void
Platform_OpenModuleBackend(platform_module *Module)
{
#ifdef _USE_LOADER
	Module->ELF = Loader_OpenShared(Module->FileName);
#else
	Module->ELF = dlopen(Module->FileName, SYS_RTLD_LAZY | SYS_RTLD_GLOBAL);
#endif
}

void
Platform_CloseModuleBackend(platform_module *Module)
{
#ifdef _USE_LOADER
	Loader_CloseShared(Module->ELF);
#else
	dlclose(Module->ELF);
#endif
	Module->ELF = NULL;
}

void __attribute__((noreturn))
Platform_Exit(u32 ExitCode)
{
	Sys_ExitGroup(ExitCode);
	while (1);
}

void
Platform_SetupArgTable(usize ArgCount, c08 **Args)
{
	_G.ArgCount = ArgCount;
	_G.Args		= Heap_AllocateA(_G.Heap, ArgCount * sizeof(string));
	for (usize I = 0; I < ArgCount; I++) _G.Args[I] = CString(Args[I]);
}

void
Platform_SetupEnvTable(usize EnvCount, c08 **EnvParams)
{
	_G.EnvTable = HashMap_InitCustom(
		_G.Heap,
		sizeof(string),
		sizeof(string),
		EnvCount * 2,
		0.5f,
		2.0f,
		(hash_func) String_HashPtr,
		NULL,
		(cmp_func) String_CmpPtr,
		NULL
	);

	for (usize I = 0; I < EnvCount; I++) {
		c08 *Param = EnvParams[I];

		usize KeySize = Mem_BytesUntil((u08 *) Param, '=');
		void *KeyText = nullptr;
		if (KeySize) {
			KeyText = Heap_AllocateA(_G.Heap, KeySize);
			Mem_Cpy(KeyText, Param, KeySize);
		}
		string Key = CLEString(KeyText, KeySize, STRING_ENCODING_ASCII);

		// TODO: It may not actually be UTF8
		usize ValueSize = Mem_BytesUntil((u08 *) Param + KeySize + 1, '\0');
		void *ValueText = nullptr;
		if (ValueSize) {
			Heap_AllocateA(_G.Heap, ValueSize);
			Mem_Cpy(ValueText, (u08 *) Param + KeySize + 1, ValueSize);
		}
		string Value = CLEString(ValueText, ValueSize, STRING_ENCODING_UTF8);

		HashMap_Add(&_G.EnvTable, &Key, &Value);
	}
}

typedef enum elf_aux_type {
	ELF_AUX_TYPE_NULL	   = 0,
	ELF_AUX_TYPE_PAGE_SIZE = 6,
} elf_aux_type;

typedef struct elf_aux {
	elf_aux_type Type;
	union {
		u64	  Value;
		void *Pointer;
		void (*Function)(void);
	};
} elf_aux;

void
Platform_CEntry(usize ArgCount, c08 **Args, c08 **EnvParams)
{
	usize EnvCount = 0;
	for (; EnvParams[EnvCount]; EnvCount++);

	elf_aux *AuxVectors = (elf_aux *) (EnvParams + EnvCount + 1);
	usize	 AuxCount	= 0;
	while (AuxVectors[AuxCount].Type != ELF_AUX_TYPE_NULL) {
		elf_aux Aux = AuxVectors[AuxCount++];
		switch (Aux.Type) {
			case ELF_AUX_TYPE_PAGE_SIZE: _G.PageSize = Aux.Value; break;
			default:
		}
	}

	_G.WindowSize	  = (v2u32){800, 600};
	_G.ExecutionState = EXECUTION_INITIALIZING;

	platform_module *UtilModule = Platform_LoadModule(STR("util"));

	Platform_SetupArgTable(ArgCount, Args);
	Platform_SetupEnvTable(EnvCount, EnvParams);

	Platform_LoadModule(CStringL("base"));

	timestamp StartTime = Platform_GetTimestamp();

	if (_G.ExecutionState == EXECUTION_INITIALIZING) {
		HASHMAP_FOREACH (
			I,
			Hash,
			string,
			Key,
			platform_module *,
			Module,
			&_G.ModuleTable
		)
		{
			stack Stack;
			if (_G.UtilIsLoaded) Stack = *Stack_Get();
			Module->Init(&_G);
			if (_G.UtilIsLoaded) *Stack_Get() = Stack;
		}

		Platform_WriteConsole(CStringL("Completed initialization!\n"));
	}

	while (_G.ExecutionState == EXECUTION_RUNNING) {
		HASHMAP_FOREACH (
			I,
			Hash,
			string,
			Key,
			platform_module *,
			Module,
			&_G.ModuleTable
		)
		{
			stack Stack;
			if (_G.UtilIsLoaded) Stack = *Stack_Get();
			Module->Update(&_G);
			if (_G.UtilIsLoaded) *Stack_Get() = Stack;
		}

		timestamp EndTime = Platform_GetTimestamp();
		r64		  Elapsed = Platform_GetSecondsElapsed(StartTime, EndTime);
		StartTime		  = EndTime;
		_G.FPS			  = 1.0f / Elapsed;

		// TODO: Handle paused execution
	}

	HASHMAP_FOREACH (
		I,
		Hash,
		string,
		Key,
		platform_module *,
		Module,
		&_G.ModuleTable
	)
	{
		if (Module->IsUtil) continue;

		stack Stack;
		if (_G.UtilIsLoaded) Stack = *Stack_Get();
		Module->Deinit(&_G);
		if (_G.UtilIsLoaded) *Stack_Get() = Stack;
		Platform_UnloadModule(Module);
	}

	DestroyWaylandDisplay(_G.Display);
	UnloadEgl();
	UnloadGbm();

	Heap_FreeA(_G.Args);
	HashMap_Free(&_G.EnvTable);

	Stack_Pop();

	UtilModule->Deinit(&_G);
	Platform_UnloadModule(UtilModule);

	Platform_Exit(0);
}
