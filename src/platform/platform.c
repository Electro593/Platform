/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "module.h"

#include <platform/platform.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <util/string.h>

void
Platform_Stub(void)
{ }

// These are simple implementations of various util functions that we need
// to have access to before we load the util module.

u32
_Mem_BytesUntil(vptr P, c08 B)
{
	u32	 Count = 0;
	u08 *PB	   = P;
	while (*PB++ != B) Count++;
	return Count;
}

string
_CString(c08 *Chars)
{
	u32 Length = _Mem_BytesUntil(Chars, 0);
	return (string){
		.Text	  = Chars,
		.Encoding = STRING_ENCODING_ASCII,
		.Length	  = Length,
	};
}

s08
_Str_Cmp(vptr A, vptr B)
{
	if (!A && !B) return 0;
	if (!A) return -1;
	if (!B) return 1;
	usize AL = _Mem_BytesUntil(A, 0) + 1;
	usize BL = _Mem_BytesUntil(B, 0) + 1;
	return _Mem_Cmp(A, B, MAX(AL, BL));
}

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
	_Mem_Set(D, B, Bytes);
	return D;
}

vptr
memcpy(vptr D, vptr S, usize Bytes)
{
	_Mem_Cpy(D, S, Bytes);
	return D;
}

s08
memcmp(vptr A, vptr B, usize Bytes)
{ return _Mem_Cmp(A, B, Bytes); }

void
Platform_Assert(
	const char *File,
	u32			Line,
	const char *Expression,
	const char *Message
)
{
	_BufInit(Buf, 2048);
	_StrToBuf(&Buf, File);
	_StrToBuf(&Buf, ": ");
	_IntToBuf(&Buf, Line, 10);
	_StrToBuf(&Buf, ": Assertion hit!\n");
	if (*Expression) {
		_StrToBuf(&Buf, "\t(");
		_StrToBuf(&Buf, Expression);
		_StrToBuf(&Buf, ") was FALSE\n");
	}
	if (*Message) {
		_StrToBuf(&Buf, "\t");
		_StrToBuf(&Buf, Message);
	}
	_StrToBuf(&Buf, "\n");
	Platform_WriteError(_BufToStr(&Buf), FALSE);
}

void
Platform_UnloadModule(platform_module *Module)
{
	stack Stack;
	if (_G.UtilIsLoaded) Stack = *Stack_Get();
	Module->Unload(&_G);
	if (_G.UtilIsLoaded) *Stack_Get() = Stack;

	Platform_CloseModuleBackend(Module);
	if (Module->IsUtil) _G.UtilIsLoaded = FALSE;
}

b08
Platform_ReloadModule(platform_module *Module)
{
	datetime LastWriteTime;
	b08		 HasLastWrite =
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

	stack Stack;
	if (_G.UtilIsLoaded) Stack = *Stack_Get();
	if (Module->Load) Module->Load(&_G, Module);
	if (_G.UtilIsLoaded) *Stack_Get() = Stack;

	if (Module->IsUtil) {
		util_funcs Funcs = *(util_funcs *) Module->Funcs;
#define EXPORT(R, N, ...) N = Funcs.N;
#define X				  UTIL_FUNCS
#include <x.h>
		_G.UtilIsLoaded = true;
	}

	return true;
}

platform_module *
Platform_LoadModule(string Name)
{
	platform_module	 _UtilModule = {0};
	platform_module *Module;

#ifdef _WIN32
	#define PLATFORM_DYNLIB_SUFFIX ".dll"
#else
	#define PLATFORM_DYNLIB_SUFFIX ".so"
#endif

	b08 UtilIsLoaded = _G.UtilIsLoaded;
	Assert(UtilIsLoaded || _Str_Cmp(Name.Text, "util") == 0);
	if (UtilIsLoaded) {
		if (HashMap_Get(&_G.ModuleTable, &Name, &Module)) return Module;

		Module = Heap_AllocateA(
			_G.Heap,
			sizeof(platform_module)
				+ 2
				+ Name.Length
				+ sizeof(PLATFORM_DYNLIB_SUFFIX)
		);
		Mem_Set(Module, 0, sizeof(platform_module));
		HashMap_Add(&_G.ModuleTable, &Name, &Module);

		Module->FileName = (c08 *) (Module + 1);
		Mem_Cpy(Module->FileName, "./", 2);
		Mem_Cpy(Module->FileName + 2, Name.Text, Name.Length);
		Mem_Cpy(
			Module->FileName + 2 + Name.Length,
			PLATFORM_DYNLIB_SUFFIX,
			sizeof(PLATFORM_DYNLIB_SUFFIX)
		);
	} else {
		Module			 = &_UtilModule;
		Module->FileName = "./util" PLATFORM_DYNLIB_SUFFIX;
		Module->IsUtil	 = true;
	}

	Module->Name = Name.Text;
	Platform_ReloadModule(Module);

	if (!UtilIsLoaded) {
		usize HeapSize = 8 * 1024 * 1024;
		vptr  Mem	   = Platform_AllocateMemory(HeapSize);
		_G.Heap		   = Heap_Init(Mem, HeapSize);

		util_state *UtilState = Module->Data;
		UtilState->StackSize  = 64 * 1024 * 1024;
		UtilState->Tls		  = Tls_Init(_G.Heap, sizeof(util_tls));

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

		Module = Heap_AllocateA(_G.Heap, sizeof(platform_module));
		Mem_Cpy(Module, &_UtilModule, sizeof(platform_module));
		HashMap_Add(&_G.ModuleTable, &Name, &Module);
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
