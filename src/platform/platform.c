/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "platform.h"

#include "module.h"

#include <os.h>
#include <platform/platform.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/alloc.h>
#include <util/basic.h>
#include <util/context.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/set.h>
#include <util/string.h>

static void
Platform_Stub(void)
{ }

// These are simple implementations of various util functions that we need
// to have access to before we load the util module.

typedef struct _platform_buf {
	usize Size;
	usize Capacity;
	c08	 *Data;
} _platform_buf;

#define _BufInit(BUF, SIZE)                                                    \
	c08			  _##BUF##Data[SIZE];                                          \
	_platform_buf BUF = {.Size = 0, .Capacity = (SIZE), .Data = _##BUF##Data};

string
_BufToStr(_platform_buf *Buf)
{
	if (!Buf || !Buf->Data) return EString();

	return (string){
		.Text	  = Buf->Data,
		.Encoding = STRING_ENCODING_ASCII,
		.Length	  = Buf->Size,
	};
}

void
_ChrToBuf(_platform_buf *Buf, char Char)
{
	if (!Buf || !Buf->Data) return;
	if (Buf->Size < Buf->Capacity) Buf->Data[Buf->Size++] = Char;
}

void
_StrToBuf(_platform_buf *Buf, const char *Str)
{
	if (!Buf || !Buf->Data) return;
	while (*Str && Buf->Size < Buf->Capacity) _ChrToBuf(Buf, *Str++);
}

void
_IntToBuf(_platform_buf *Buf, usize Value, u08 Radix)
{
	if (!Buf || !Buf->Data) return;
	if (!Radix || Radix > 16) return;

	static const char *Encoding = "0123456789abcdef";

	if (Radix == 16) _StrToBuf(Buf, "0x");
	else if (Radix == 8) _StrToBuf(Buf, "0");
	else if (Radix == 2) _StrToBuf(Buf, "0b");

	usize ValueCpy = Value;
	usize Len	   = 0;
	do {
		ValueCpy /= Radix;
		Len++;
	} while (ValueCpy);

	usize NewSize = Buf->Size;
	for (usize I = 0; I < Len; I++) {
		usize Idx = Buf->Size + Len - I - 1;
		if (Idx < Buf->Capacity) {
			Buf->Data[Idx] = Encoding[Value % Radix];
			NewSize++;
		}
		Value /= Radix;
	}

	Buf->Size = NewSize;
}

vptr
memset(vptr D, u08 B, usize Bytes)
{
	Mem_Set(D, B, Bytes);
	return D;
}

vptr
memcpy(vptr D, vptr S, usize Bytes)
{
	Mem_Cpy(D, S, Bytes);
	return D;
}

s08
memcmp(vptr A, vptr B, usize Bytes)
{ return Mem_Cmp(A, B, Bytes); }

void
Platform_UnloadModule(platform_module *Module)
{
	stack Stack = *Stack_Get();
	Module->Unload(&_G);
	*Stack_Get() = Stack;

	Platform_CloseModuleBackend(Module);
}

bool
Platform_ReloadModule(platform_module *Module)
{
	datetime LastWriteTime;
	bool	 HasLastWrite =
		Platform_GetFileTime(Module->FileName, 0, 0, &LastWriteTime);

	if (Platform_IsModuleBackendOpened(Module)) {
		if (!HasLastWrite
			|| Platform_CmpFileTime(Module->LastWriteTime, LastWriteTime)
				   != LESS)
			return FALSE;

		Platform_UnloadModule(Module);
	}
	if (HasLastWrite) Module->LastWriteTime = LastWriteTime;

	Platform_OpenModuleBackend(Module);
	if (!Module->Backend) return false;

	Platform_GetProcAddress(Module, "Load", (vptr *) &Module->Load);
	if (!Module->Load) Module->Load = (vptr) Platform_Stub;
	Platform_GetProcAddress(Module, "Init", (vptr *) &Module->Init);
	if (!Module->Init) Module->Init = (vptr) Platform_Stub;
	Platform_GetProcAddress(Module, "Update", (vptr *) &Module->Update);
	if (!Module->Update) Module->Update = (vptr) Platform_Stub;
	Platform_GetProcAddress(Module, "Deinit", (vptr *) &Module->Deinit);
	if (!Module->Deinit) Module->Deinit = (vptr) Platform_Stub;
	Platform_GetProcAddress(Module, "Unload", (vptr *) &Module->Unload);
	if (!Module->Unload) Module->Unload = (vptr) Platform_Stub;

	stack Stack = *Stack_Get();
	if (Module->Load) Module->Load(&_G, Module);
	*Stack_Get() = Stack;

	return true;
}

platform_module *
Platform_LoadModule(string Name)
{
	platform_module *Module;

#if __ELF__
	#define PLATFORM_DYNLIB_SUFFIX ".so"
#else
	#define PLATFORM_DYNLIB_SUFFIX ".dll"
#endif

	if (HashMap_Get(&_G.ModuleTable, &Name, &Module)) return Module;

	Module = Heap_AllocateA(
		_G.Heap,
		sizeof(platform_module) + Name.Length + sizeof(PLATFORM_DYNLIB_SUFFIX)
	);
	Mem_Set(Module, 0, sizeof(platform_module));
	HashMap_Add(&_G.ModuleTable, &Name, &Module);

	Module->FileName = (c08 *) (Module + 1);
	Mem_Cpy(Module->FileName, Name.Text, Name.Length);
	Mem_Cpy(
		Module->FileName + Name.Length,
		PLATFORM_DYNLIB_SUFFIX,
		sizeof(PLATFORM_DYNLIB_SUFFIX)
	);

	Module->Name = Name.Text;
	if (!Platform_ReloadModule(Module)) {
		HashMap_Remove(&_G.ModuleTable, &Name, nullptr, nullptr);
		Heap_FreeA(Module);
		return nullptr;
	}

	return Module;
}

string
Platform_GetEnvParam(string Key)
{
	string Value;
	if (HashMap_Get(&_G.EnvTable, &Key, &Value)) return Value;
	return EString();
}

void
Platform_SetEnvParam(string Key, string Value)
{
	string StoredKey, OldValue;

	if (Value.Text) {
		// TODO: Proper string copy function
		string KeyCopy = Key;
		if (Key.Text) {
			KeyCopy.Text = Heap_AllocateA(_G.Heap, Key.Length);
			Mem_Cpy(KeyCopy.Text, Key.Text, Key.Length);
		}

		string ValueCopy = Value;
		if (Value.Text) {
			ValueCopy.Text = Heap_AllocateA(_G.Heap, Value.Length);
			Mem_Cpy(ValueCopy.Text, Value.Text, Value.Length);
		}

		bool Added = HashMap_Set(
			&_G.EnvTable,
			&KeyCopy,
			&ValueCopy,
			&StoredKey,
			&OldValue
		);
		if (!Added) {
			Heap_FreeA(KeyCopy.Text);
			Heap_FreeA(OldValue.Text);
		}
	} else if (HashMap_Remove(&_G.EnvTable, &Key, &StoredKey, &OldValue)) {
		Heap_FreeA(StoredKey.Text);
		Heap_FreeA(OldValue.Text);
	}

	Platform_SetProcEnvParam(Key, Value);
}

static void
DefaultAssert(
	s32		 ExitCode,
	location Location,
	string	 Expression,
	string	 Message,
	va_list	 Args
)
{
	// TODO: String builder
	string Result;
	TMP {
		Result =
			FStringL("In %s: assertion failed", LocationToString(Location));
		if (Message.Text)
			Result = FStringL("%s: %s", Result, FVString(Message, Args));

		if (Expression.Text) {
			auto Carets = AllocTemp(String_GetCount(&Expression));
			MemSet(AssertNonnull(Carets.Data), '^', Carets.Size);
			Result = FStringL(
				"%s\n\n\t%s\n\t%s\n",
				Result,
				Expression,
				STRB(Carets)
			);
		}

		Result = FStringL("%s\n", Result);
	}

	Platform_WriteError(Result, ExitCode);
}

void
InitContext()
{
	PushContext(&_G.Context);
	_G.Context.Allocator	 = CreateBlockAllocator(64 * 1024 * 1024, 0);
	_G.Context.TempAllocator = CreateBumpAllocator(1 * 1024 * 1024, 0);
	_G.Context.Assert		 = DefaultAssert;
}

void
DestroyContext()
{
	Assert(GetContext() == &_G.Context);
	Assert(!AllocStats(_G.Context.Allocator).Used);
	Assert(!AllocStats(_G.Context.TempAllocator).Used);
	AllocDestroy(_G.Context.Allocator);
	AllocDestroy(_G.Context.TempAllocator);
	PopContext(&_G.Context);
}

static s32
ThreadEntry(void * nullable Data)
{
	thread * nullable Thread = Data;
	if (!Thread) return 0;
	PushContext(&Thread->Context);
	auto Result = Thread->Callback(Thread->UserData);
	PopContext(&Thread->Context);
	return Result;
}

thread * nullable
CreateThread(
	s32 (* nonnull Callback)(void * nullable UserData),
	void * nullable UserData
)
{
	thread * nullable Thread = Heap_AllocateA(_G.Heap, sizeof(*Thread));

	auto Ctx  = GetContext();
	auto Temp = Ctx->TempAllocator;
	if (!AllocCaps(Temp).Multithreaded)
		Temp = CreateBumpAllocator(1 * 1024 * 1024, 0);

	*Thread = (thread){
		.Context  = *Ctx,
		.Temp	  = Temp,
		.Callback = Callback,
		.UserData = UserData
	};

	Thread->Context.TempAllocator = Temp;
	if (!AllocCaps(Thread->Context.Allocator).Multithreaded)
		Thread->Context.Allocator = Temp;

	auto Handle = CreateOsThread(ThreadEntry, Thread);
	if (!Handle) {
		Heap_FreeA(Thread);
		return nullptr;
	}

	Thread->Handle = (void *) Handle;
	return Thread;
}

s32
JoinThread(thread * nullable Thread)
{
	if (!Thread) return 0;
	auto Result = JoinOsThread(Thread->Handle);
	AllocDestroy(Thread->Temp);
	Heap_FreeA(Thread);
	return Result;
}
