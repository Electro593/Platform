/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "egl.h"
#include "gbm.h"
#include "wayland.h"

#include <os.h>
#include <platform/opengl.h>
#include <platform/platform.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/alloc.h>
#include <util/context.h>
#include <util/memory.h>
#include <util/module.h>
#include <util/set.h>
#include <util/string.h>
#include <util/tls.h>
#include <util/vector.h>

platform_state _G;

extern void (* const nonnull __init_array_start[])();
extern void (* const nonnull __init_array_end[])();
extern void (* const nonnull __fini_array_start[])();
extern void (* const nonnull __fini_array_end[])();

#define CHECK(Status) ((ssize) (Status) >= 0 || (ssize) (Status) < -4096)

#if defined(_DEBUG)
	#define VALIDATE(Result, ErrorMessage)       \
		do {                                     \
			ssize Status = (ssize) Result;       \
			Assert(CHECK(Status), ErrorMessage); \
		} while (0)
#else
	#define VALIDATE(Result, ErrorMessage)      \
		do {                                    \
			ssize Status = (ssize) Result;      \
			if (!CHECK(Status)) OsExit(Status); \
		} while (0)
#endif

opengl_funcs OpenGLFuncs;

void Platform_OpenModuleBackend(platform_module *Module);
b08 Platform_IsModuleBackendOpened(platform_module *Module);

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
		LinuxExit(-1);
	}

	Platform_OpenModuleBackend(&Gbm);
	if (!Platform_IsModuleBackendOpened(&Gbm)) {
		FPrintL("Failed to load gbm.so!\n");
		LinuxExit(-1);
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
Platform_CreateWindow(string Name, u32 Width, u32 Height)
{
	if (_G.Surface) return true;
	if (!OpenGLFuncs.Initialized) Platform_LoadOpenGL();
	if (!_G.Display) {
		_G.Display = CreateWaylandDisplay(_G.Heap);
		if (_G.Display && OpenGLFuncs.Initialized) {
			_G.Surface = CreateWaylandSurface(_G.Display, Name, Width, Height);
			return _G.Surface;
		}
	}
	return false;
}

u64
Platform_GetFileLength(file_handle FileHandle)
{
	linux_stat Stat;
	s32		   Result = LinuxFileStat(FileHandle.FileDescriptor, &Stat);
	VALIDATE(Result, "Failed to stat the file");
	return Stat.Size;
}

typedef struct thread_data {
	const context *Context;
	s32 (*Callback)(void *UserData);
	void *UserData;
} thread_data;

static void *
ThreadEntry(void *Data)
{
	thread_data *ThreadData = (thread_data *) Data;

	s32 Result;
	CTX (Ctx, Ctx = *ThreadData->Context) {
		bool NewTemp = !AllocCaps(Ctx.TempAllocator).Multithreaded;
		if (NewTemp)
			Ctx.TempAllocator = CreateBumpAllocator(1 * 1024 * 1024, 0);
		if (!AllocCaps(Ctx.Allocator).Multithreaded)
			Ctx.Allocator = Ctx.TempAllocator;

		Result = ThreadData->Callback(ThreadData->UserData);

		if (NewTemp) AllocDestroy(Ctx.TempAllocator);
	}

	return (void *) (usize) Result;
}

bool
Platform_CreateThread(
	thread_handle *ThreadHandle,
	s32 (*Callback)(void *UserData),
	void *UserData
)
{
	ThreadHandle->ThreadData =
		New(thread_data, GetContext(), Callback, UserData);

	return !pthread_create(
		&ThreadHandle->PThread,
		nullptr,
		ThreadEntry,
		ThreadHandle->ThreadData
	);
}

s32
Platform_JoinThread(thread_handle ThreadHandle)
{
	void *Retval;
	s32	  Result = pthread_join(ThreadHandle.PThread, &Retval);
	FreeT(ThreadHandle.ThreadData);
	return Result ? Result : (s32) (ssize) Retval;
}

b08
Platform_OpenFile(file_handle *FileHandle, c08 *FileName, file_mode OpenMode)
{
	linux_open_flags Flags = 0;
	linux_open_mode	 Mode  = 0;

	// TODO Append is incorrect, need to handle offsets better with win32

	if ((OpenMode & FILE_READ) && (OpenMode & FILE_WRITE))
		Flags |= LINUX_OPEN_READWRITE;
	else if (OpenMode & FILE_READ) Flags |= LINUX_OPEN_READONLY;
	else if (OpenMode & FILE_WRITE) Flags |= LINUX_OPEN_WRITEONLY;
	else return FALSE;

	if (OpenMode & FILE_CREATE) {
		Flags |= LINUX_OPEN_CREATE;
		Mode  |= LINUX_CREATE_USER_READ
			   | LINUX_CREATE_USER_WRITE
			   | LINUX_CREATE_GROUP_READ
			   | LINUX_CREATE_GROUP_WRITE
			   | LINUX_CREATE_OTHERS_READ
			   | LINUX_CREATE_OTHERS_WRITE;
	}

	if ((OpenMode & FILE_APPEND) == FILE_APPEND) Flags |= LINUX_OPEN_APPEND;
	if ((OpenMode & FILE_CLEAR) == FILE_CLEAR) Flags |= LINUX_OPEN_TRUNCATE;

	s32 FD		= LinuxOpen(FileName, Flags, Mode);
	b08 Success = CHECK(FD);

	FileHandle->FileDescriptor = Success ? FD : -1;

	return Success;
}

u64
Platform_ReadFile(file_handle FileHandle, vptr Dest, u64 Length, u64 Offset)
{
	if (Offset != (usize) -1)
		VALIDATE(
			LinuxSeek(FileHandle.FileDescriptor, Offset, LINUX_SEEK_BEGINNING),
			"Failed to seek file"
		);
	s64 BytesRead = LinuxRead(FileHandle.FileDescriptor, Dest, Length);
	VALIDATE(BytesRead, "Failed to read file");
	return BytesRead;
}

u64
Platform_WriteFile(file_handle FileHandle, vptr Src, u64 Length, u64 Offset)
{
	if (Offset != (usize) -1)
		VALIDATE(
			LinuxSeek(FileHandle.FileDescriptor, Offset, LINUX_SEEK_BEGINNING),
			"Failed to seek file"
		);
	s64 BytesWritten = LinuxWrite(FileHandle.FileDescriptor, Src, Length);
	VALIDATE(BytesWritten, "Failed to write file");
	return BytesWritten;
}

void
Platform_WriteConsole(string Message)
{
	VALIDATE(
		LinuxWrite(LINUX_STDOUT_FILENO, Message.Text, Message.Length),
		"Failed to write to stdout"
	);
}

void
Platform_WriteError(string Message, u32 Exit)
{
	// Can't validate here since Assert calls this
	LinuxWrite(LINUX_STDERR_FILENO, Message.Text, Message.Length);
	if (Exit) OsExit(Exit);
}

void
Platform_CloseFile(file_handle FileHandle)
{ VALIDATE(LinuxClose(FileHandle.FileDescriptor), "Failed to close the file"); }

b08
Platform_GetFileTime(
	c08		 *FileName,
	datetime *CreationTime,
	datetime *LastAccessTime,
	datetime *LastWriteTime
)
{
	linux_statx Stat;

	file_handle FileHandle;
	if (!Platform_OpenFile(&FileHandle, FileName, FILE_READ)) return FALSE;

	linux_statx_mask_flags MaskFlags = 0;
	if (CreationTime) MaskFlags |= LINUX_STATX_MASK_BTIME;
	if (LastAccessTime) MaskFlags |= LINUX_STATX_MASK_ATIME;
	if (LastWriteTime) MaskFlags |= LINUX_STATX_MASK_MTIME;

	s32 Result = LinuxStatX(
		FileHandle.FileDescriptor,
		"",
		LINUX_STATX_FLAG_EMPTY_PATH,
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

timestamp
Platform_GetTimestamp(void)
{
	timestamp Timestamp;
	LinuxGetClockTime(LINUX_CLOCK_MONOTONIC, &Timestamp.Value);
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
Platform_SetProcEnvParam(unused string Key, unused string Value)
{
	// Nothing to do here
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
	*ProcOut = Loader_GetSymbol(Module->Backend, Name);
#else
	*ProcOut = dlsym(Module->Backend, Name);
#endif
}

s32
Platform_GetThreadId()
{ return LinuxGetTid(); }

b08
Platform_IsModuleBackendOpened(platform_module *Module)
{ return Module->Backend != NULL; }

void
Platform_OpenModuleBackend(platform_module *Module)
{
#ifdef _USE_LOADER
	Module->Backend = Loader_OpenShared(Module->FileName);
#else
	Module->Backend =
		dlopen(Module->FileName, LINUX_RTLD_LAZY | LINUX_RTLD_GLOBAL);
	if (!Module->Backend) Platform_WriteError(CString((c08 *) dlerror()), 1);
#endif
}

void
Platform_CloseModuleBackend(platform_module *Module)
{
#ifdef _USE_LOADER
	Loader_CloseShared(Module->Backend);
#else
	dlclose(Module->Backend);
#endif
	Module->Backend = NULL;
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
			ValueText = Heap_AllocateA(_G.Heap, ValueSize);
			Mem_Cpy(ValueText, (u08 *) Param + KeySize + 1, ValueSize);
		}
		string Value = CLEString(ValueText, ValueSize, STRING_ENCODING_UTF8);

		HashMap_Add(&_G.EnvTable, &Key, &Value);
	}
}

void
Platform_RunTests()
{
	void (*Test)();

	void *Util = dlopen("util.so", LINUX_RTLD_LAZY);
	Test	   = dlsym(Util, "Test");
	if (Test) Test();
	dlclose(Util);

	HASHMAP_FOREACH_VALUE (&_G.ModuleTable, platform_module *) {
		Platform_GetProcAddress(It, "Test", (void *) &Test);
		if (Test) Test();
	}

	FPrintL("\nAll tests ran successfully!\n");
	OsExit(0);
}

void
Platform_CEntry()
{
	void (* const nonnull *Init)() = __init_array_start;
	while (Init < __init_array_end) (*Init++)();

	OsInit();

	context Ctx = {};
	PushContext(&Ctx);
	Ctx.Allocator	  = CreateBlockAllocator(64 * 1024 * 1024, 0);
	Ctx.TempAllocator = CreateBumpAllocator(1 * 1024 * 1024, 0);

	usize HeapSize	 = 8 * 1024 * 1024;
	vptr  Mem		 = OsAlloc(HeapSize);
	_G.Heap			 = Heap_Init(Mem, HeapSize);
	G_Util.StackSize = 64 * 1024 * 1024;
	G_Util.Tls		 = Tls_Init(_G.Heap, sizeof(util_tls));

	Stack_Push();
	_G.ModuleTable = HashMap_InitCustom(
		_G.Heap,
		sizeof(string),
		sizeof(platform_module *),
		32,
		0.5f,
		2.0f,
		(hash_func) String_HashPtr,
		NULL,
		(cmp_func) String_CmpPtr,
		NULL
	);

	_G.WindowSize	  = V2u32(800, 600);
	_G.ExecutionState = EXECUTION_INITIALIZING;

	Platform_SetupArgTable(G_Os.ArgCount, G_Os.Args);
	Platform_SetupEnvTable(G_Os.EnvCount, G_Os.Env);

	for (usize I = 0; I < _G.ArgCount; I++)
		if (!String_Cmp(_G.Args[I], STR("-RunTests"))) Platform_RunTests();

	Platform_LoadModule(CStringL("base"));

	timestamp StartTime = Platform_GetTimestamp();

	if (_G.ExecutionState == EXECUTION_INITIALIZING) {
		HASHMAP_FOREACH_VALUE (&_G.ModuleTable, platform_module *) {
			stack Stack = *Stack_Get();
			It->Init(&_G);
			*Stack_Get() = Stack;
		}

		Platform_WriteConsole(CStringL("Completed initialization!\n"));
	}

	while (_G.ExecutionState == EXECUTION_RUNNING) {
		HASHMAP_FOREACH_VALUE (&_G.ModuleTable, platform_module *) {
			stack Stack = *Stack_Get();
			It->Update(&_G);
			*Stack_Get() = Stack;
		}

		if (_G.Surface) SwapWaylandBuffers(_G.Surface);

		timestamp EndTime = Platform_GetTimestamp();
		r64		  Elapsed = Platform_GetSecondsElapsed(StartTime, EndTime);
		StartTime		  = EndTime;
		_G.FPS			  = 1.0f / Elapsed;

		// TODO: Handle paused execution
	}

	HASHMAP_FOREACH_VALUE (&_G.ModuleTable, platform_module *) {
		stack Stack = *Stack_Get();
		It->Deinit(&_G);
		*Stack_Get() = Stack;
		Platform_UnloadModule(It);
	}

	DestroyWaylandDisplay(_G.Display);
	UnloadEgl();
	UnloadGbm();

	Heap_FreeA(_G.Args);
	HashMap_Free(&_G.EnvTable);

	Stack_Pop();

	Assert(GetContext() == &Ctx);
	Assert(!AllocStats(Ctx.Allocator).Used);
	Assert(!AllocStats(Ctx.TempAllocator).Used);
	AllocDestroy(Ctx.Allocator);
	AllocDestroy(Ctx.TempAllocator);
	PopContext(&Ctx);

	OsExit(0);
}

static void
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
			case ELF_AT_NULL  : goto done;
			case ELF_AT_PAGESZ: G_Os.PageSize = Aux.Val;
		}
	}
done:

	G_Os.FiniArrayStart = __fini_array_start;
	G_Os.FiniArrayEnd	= __fini_array_end;
}

section(.preinit_array) static auto PreInitProc = PreInit;
