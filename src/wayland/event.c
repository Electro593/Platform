/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "event.h"

#include "client.h"
#include "debug.h"

#include <platform/linux/linux.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <util/string.h>
#include <wayland.h>
#include <wayland/core.h>
#include <wayland/object.h>

static usize
GetArgSize(char C)
{
	switch (C) {
		case 'i': return sizeof(wl_int);
		case 'u': return sizeof(wl_uint);
		case 'r': return sizeof(wl_fixed);
		case 'f': return sizeof(wl_file);
		case 's': return sizeof(wl_string);
		case 'a': return sizeof(wl_array);
		case 'n': return sizeof(wl_object *);
		case 'o': return sizeof(wl_object *);
		case 'd': return sizeof(wl_object *);
		default : Assert(false); return 0;
	}
}

static void
GetArgData(
	client *Client,
	event  *Event,
	usize  *CI,
	usize  *WI,
	usize  *FI,
	char	C,
	void   *DataOut
)
{
	wl_uint *Words = Event->Data;
	wl_file *Files = (wl_file *) (Event->Data + Event->WordCount);

	switch (C) {
		case 'i':
			wl_int Int			= Words[(*WI)++];
			*(wl_int *) DataOut = Int;
			break;
		case 'u':
			wl_uint Uint		 = Words[(*WI)++];
			*(wl_uint *) DataOut = Uint;
			break;
		case 'r':
			s32 Fixed			  = Words[(*WI)++];
			*(wl_fixed *) DataOut = WlFixed(Fixed >> 8, Fixed & 0xFF);
			break;
		case 'f':
			wl_file File		 = Files[(*FI)++];
			*(wl_file *) DataOut = File;
			break;
		case 's':
			usize StringLength = Words[(*WI)++];
			void *StringText   = &Words[*WI];
			*WI += ALIGN_UP(StringLength, sizeof(wl_uint)) / sizeof(wl_uint);
			if (StringLength)
				*(wl_string *) DataOut = CLEString(
					StringText,
					StringLength - 1,
					STRING_ENCODING_UTF8
				);
			else *(wl_string *) DataOut = NString();
			break;
		case 'a':
			usize ArraySize = Words[(*WI)++];
			void *ArrayData = &Words[*WI];
			*WI += ALIGN_UP(ArraySize, sizeof(wl_uint)) / sizeof(wl_uint);
			*(wl_array *) DataOut =
				WlArray(ArraySize, ArraySize ? ArrayData : nullptr);
			break;
		case 'n':
			const wl_interface *Interface =
				Event->Interface->Events[Event->Opcode].Constructors[(*CI)++];
			if (!Interface) {
				usize NameLength = Words[(*WI)++];
				*WI += ALIGN_UP(NameLength, sizeof(wl_uint)) / sizeof(wl_uint);
				(*WI)++;
			}
			u32 NewId				= Words[(*WI)++];
			*(wl_object **) DataOut = &GetObject(Client, NewId)->Wl;
			break;
		case 'o':
			u32		ObjectId		= Words[(*WI)++];
			object *Object			= GetObject(Client, ObjectId);
			*(wl_object **) DataOut = Object ? &Object->Wl : nullptr;
			break;
		case 'd':
			u32		DestroyedId		= Words[(*WI)++];
			object *Destroyed		= GetObject(Client, DestroyedId);
			*(wl_object **) DataOut = Destroyed ? &Destroyed->Wl : nullptr;
			break;
		default: Assert(false);
	}
}

void
DestroyEvent(client *Client, event *Event, bool Dispatched, bool Handled)
{
	Assert(Client);
	Assert(Event);

	wl_uint *Words = Event->Data;
	wl_file *Files = (wl_file *) (Event->Data + Event->WordCount);

	string Format = Event->Interface->Events[Event->Opcode].Format;
	for (usize I = 1, CI = 0, WI = 0, FI = 0; I < Format.Length; I++) {
		char C = Format.Text[I];
		if (I < Format.Length - 1 && Format.Text[I + 1] == '?') I++;
		switch (C) {
			case 'i': WI++; break;
			case 'u': WI++; break;
			case 'r': WI++; break;
			case 'f':
				if (!Handled) Sys_Close(Files[FI++]);
				break;
			case 's':
				usize StringLength = Words[WI++];
				WI += ALIGN_UP(StringLength, sizeof(wl_uint)) / sizeof(wl_uint);
				break;
			case 'a':
				usize ArraySize = Words[WI++];
				WI += ALIGN_UP(ArraySize, sizeof(wl_uint)) / sizeof(wl_uint);
				break;
			case 'n':
				const wl_interface *Interface =
					Event->Interface->Events[Event->Opcode].Constructors[CI++];
				if (!Interface) {
					usize NameLength = Words[WI++];
					WI +=
						ALIGN_UP(NameLength, sizeof(wl_uint)) / sizeof(wl_uint);
					WI++;
				}
				u32 NewId = Words[WI++];
				if (NewId) {
					if (!Handled) ReleaseObject(Client, NewId, true);
					ReleaseObject(Client, NewId, false);
				}
				break;
			case 'o':
				u32 ObjectId = Words[WI++];
				if (ObjectId) ReleaseObject(Client, ObjectId, false);
				break;
			case 'd':
				u32 DestroyedId = Words[WI++];
				if (DestroyedId) {
					if (Dispatched) ReleaseObject(Client, DestroyedId, true);
					ReleaseObject(Client, DestroyedId, false);
				}
				break;
			default: Assert(false);
		}
	}

	if (Event->ObjectId) {
		if (Format.Text[0] == 'd' && Dispatched)
			ReleaseObject(Client, Event->ObjectId, true);
		ReleaseObject(Client, Event->ObjectId, false);
	}

	Heap_FreeA(Event);
}

static void
EventError(
	client		   *Client,
	event		   *Event,
	object		   *Object,
	wl_client_error Code,
	char		   *Format,
	...
)
{
	va_list Args;
	VA_Start(Args, Format);
	Stack_Push();
	ClientErrorV(
		Client,
		Object,
		Code,
		FStringL(
			"in event for object %u, opcode %u: %s",
			Event->ObjectId,
			Event->Opcode,
			CString(Format)
		),
		Args
	);
	Stack_Pop();
	VA_End(Args);
}

static void
EventArgError(
	client		   *Client,
	event		   *Event,
	usize			ArgIndex,
	wl_client_error Code,
	char		   *Format,
	...
)
{
	object *Object = GetObject(Client, Event->ObjectId);
	va_list Args;
	VA_Start(Args, Format);
	Stack_Push();
	ClientErrorV(
		Client,
		Object,
		Code,
		FStringL(
			"in %s.Events->%s, argument %zu: %s",
			Event->Interface->Name,
			Event->Interface->Events[Event->Opcode].Name,
			ArgIndex + 1,
			CString(Format)
		),
		Args
	);
	Stack_Pop();
	VA_End(Args);
}

static bool
ReadEventHeader(client *Client)
{
	event *Event = Client->PartialEvent;
	if (Event) return true;

	if (Client->InWordsSize < 2 * sizeof(wl_uint)) return false;

	wl_uint *Words = (wl_uint *) (Client->InWords + Client->InWordsBase);
	Assert((usize) Words % sizeof(wl_uint) == 0);

	u32 ObjectId		= Words[0];
	u16 Opcode			= Words[1] & 0xFFFF;
	u16 WordsSizeNeeded = Words[1] >> 16;

	const wl_interface *Interface;
	object			   *Object = AcquireObject(Client, ObjectId, &Interface);

	event ErrorEvent = {.ObjectId = ObjectId, .Opcode = Opcode};
	if (!Interface) {
		EventError(
			Client,
			&ErrorEvent,
			Object,
			WL_CLIENT_ERROR_BAD_EVENT,
			"object does not exist",
			ObjectId
		);
		return false;
	}

	if (WordsSizeNeeded < 2 * sizeof(wl_uint)) {
		EventError(
			Client,
			&ErrorEvent,
			Object,
			WL_CLIENT_ERROR_BAD_EVENT,
			"event size %u must be at least %u bytes",
			WordsSizeNeeded,
			2 * sizeof(wl_uint)
		);
		if (Object) ReleaseObject(Client, ObjectId, false);
		return false;
	}

	if (WordsSizeNeeded % sizeof(wl_uint)) {
		EventError(
			Client,
			&ErrorEvent,
			Object,
			WL_CLIENT_ERROR_BAD_EVENT,
			"event size %u must be aligned to %u bytes",
			WordsSizeNeeded,
			sizeof(wl_uint)
		);
		if (Object) ReleaseObject(Client, ObjectId, false);
		return false;
	}

	if (Opcode >= Interface->EventCount) {
		EventError(
			Client,
			&ErrorEvent,
			Object,
			WL_CLIENT_ERROR_BAD_EVENT,
			"object only has %u events",
			Interface->EventCount
		);
		if (Object) ReleaseObject(Client, ObjectId, false);
		return false;
	}

	usize  FileCount = 0;
	string Format	 = Interface->Events[Opcode].Format;
	for (usize I = 0; I < Format.Length; I++)
		if (Format.Text[I] == 'f') FileCount++;
	usize FilesSizeNeeded = FileCount * sizeof(wl_file);

	Client->InWordsSize -= 2 * sizeof(wl_uint);
	Client->InWordsBase += 2 * sizeof(wl_uint);
	Client->InWordsBase &= Client->BufferSize - 1;
	WordsSizeNeeded		-= 2 * sizeof(wl_uint);
	u16 WordCount		 = WordsSizeNeeded / sizeof(wl_uint);

	usize EventSize = sizeof(event) + WordsSizeNeeded + FilesSizeNeeded;
	Event			= Heap_AllocateA(Client->Heap, EventSize);
	if (!Event) {
		ClientError(
			Client,
			WL_CLIENT_ERROR_NO_MEMORY,
			"failed to allocate %zu bytes for event",
			EventSize
		);
		if (Object) ReleaseObject(Client, ObjectId, false);
		return false;
	}

	*Event = (event){
		nullptr,
		Interface,
		Object ? ObjectId : 0,
		Opcode,
		WordCount,
		FileCount,
	};

	Client->PartialEvent		 = Event;
	Client->EventWordBytesNeeded = WordsSizeNeeded;
	Client->EventFileBytesNeeded = FilesSizeNeeded;
	return true;
}

static bool
ReadEventData(client *Client)
{
	event *Event = Client->PartialEvent;

	wl_uint *Words = Event->Data;
	wl_file *Files = (wl_file *) (Event->Data + Event->WordCount);
	static_assert(sizeof(Words[0]) == sizeof(Files[0]));

	usize WordBytesToCopy = Client->EventWordBytesNeeded;
	usize FileBytesToCopy = Client->EventFileBytesNeeded;
	if (WordBytesToCopy > Client->InWordsSize)
		WordBytesToCopy = Client->InWordsSize;
	if (FileBytesToCopy > Client->InFilesSize)
		FileBytesToCopy = Client->InFilesSize;

	Mem_Cpy(
		(u08 *) (Words + Event->WordCount) - Client->EventWordBytesNeeded,
		Client->InWords + Client->InWordsBase,
		WordBytesToCopy
	);
	Mem_Cpy(
		(u08 *) (Files + Event->FileCount) - Client->EventFileBytesNeeded,
		Client->InFiles + Client->InFilesBase,
		FileBytesToCopy
	);

	Client->InWordsSize -= WordBytesToCopy;
	Client->InFilesSize -= FileBytesToCopy;
	Client->InWordsBase += WordBytesToCopy;
	Client->InFilesBase += FileBytesToCopy;
	Client->InWordsBase &= Client->BufferSize - 1;
	Client->InFilesBase &= Client->BufferSize - 1;

	Client->EventWordBytesNeeded -= WordBytesToCopy;
	Client->EventFileBytesNeeded -= FileBytesToCopy;

	return !Client->EventWordBytesNeeded && !Client->EventFileBytesNeeded;
}

event *
ReadEvent(client *Client)
{
	if (Client->BadEventBuffer) return nullptr;
	if (!ReadEventHeader(Client)) return nullptr;
	if (!ReadEventData(Client)) return nullptr;

	event	*Event	= Client->PartialEvent;
	object	*Object = GetObject(Client, Event->ObjectId);
	wl_uint *Words	= Event->Data;

	string Format = Event->Interface->Events[Event->Opcode].Format;
	usize  AI	  = 0;
	for (usize I = 1, CI = 0, WI = 0; I < Format.Length; I++, AI++) {
		char C		  = Format.Text[I];
		bool Nullable = I < Format.Length - 1 && Format.Text[I + 1] == '?';
		if (Nullable) I++;

		switch (C) {
			case 'i': WI++; break;
			case 'u': WI++; break;
			case 'r': WI++; break;
			case 'f': break;
			case 's':
				if (++WI > Event->WordCount) break;
				usize StringLength = Words[WI - 1];
				void *StringText   = &Words[WI];
				WI += ALIGN_UP(StringLength, sizeof(wl_uint)) / sizeof(wl_uint);
				if (WI > Event->WordCount) break;

				string String = NString();
				if (StringLength)
					String = CLEString(
						StringText,
						StringLength - 1,
						STRING_ENCODING_UTF8
					);

				if (!String.Text && !Nullable) {
					EventArgError(
						Client,
						Event,
						AI,
						WL_CLIENT_ERROR_BAD_EVENT,
						"string cannot be null"
					);
					goto cleanup;
				}

				usize NullByteIndex = String_FindCharFromLeft(String, 0);
				if (NullByteIndex != USIZE_MAX) {
					EventArgError(
						Client,
						Event,
						AI,
						WL_CLIENT_ERROR_BAD_EVENT,
						"string has an interior null byte at index %zu in %s",
						NullByteIndex,
						String
					);
					goto cleanup;
				}
				break;
			case 'a':
				if (++WI > Event->WordCount) break;
				usize ArraySize = Words[WI - 1];
				WI += ALIGN_UP(ArraySize, sizeof(wl_uint)) / sizeof(wl_uint);
				break;
			case 'n':
				const wl_interface *Interface =
					Event->Interface->Events[Event->Opcode].Constructors[CI++];
				u32 Version = 0;
				if (!Interface) {
					if (++WI > Event->WordCount) break;
					usize NameLength = Words[WI - 1];
					void *NameText	 = &Words[WI];
					WI +=
						ALIGN_UP(NameLength, sizeof(wl_uint)) / sizeof(wl_uint);
					if (WI > Event->WordCount) break;

					if (!NameLength) {
						EventArgError(
							Client,
							Event,
							AI,
							WL_CLIENT_ERROR_BAD_EVENT,
							"interface name cannot be null"
						);
						goto cleanup;
					}

					string Name = CLEString(
						NameText,
						NameLength - 1,
						STRING_ENCODING_UTF8
					);
					Interface = FindInterface(Client, Name);

					if (!Interface) {
						EventArgError(
							Client,
							Event,
							AI,
							WL_CLIENT_ERROR_UNKNOWN_INTERFACE,
							"interface %s must be registered",
							Name
						);
						goto cleanup;
					}

					AI++;
					if (++WI > Event->WordCount) break;
					Version = Words[WI - 1];
					AI++;
				}

				if (++WI > Event->WordCount) break;
				u32		NewId	  = Words[WI - 1];
				object *NewObject = CreateChildObject(
					Object ? Object : &Client->Display->Object,
					Interface,
					Version,
					NewId
				);
				if (NewObject) {
					NewObject = AcquireObject(Client, NewId, nullptr);
					Assert(NewObject);
				} else {
					Words[WI - 1] = 0;
				}
				break;
			case 'o':
				if (++WI > Event->WordCount) break;
				u32 ObjectId = Words[WI - 1];
				if (!Nullable && !ObjectId) {
					EventArgError(
						Client,
						Event,
						AI,
						WL_CLIENT_ERROR_BAD_EVENT,
						"object cannot be null"
					);
					goto cleanup;
				}
				if (ObjectId && !AcquireObject(Client, ObjectId, nullptr))
					Words[WI - 1] = 0;
				break;
			case 'd':
				if (++WI > Event->WordCount) break;
				u32 DestroyedId = Words[WI - 1];
				if (!Nullable && !DestroyedId) {
					EventArgError(
						Client,
						Event,
						AI,
						WL_CLIENT_ERROR_BAD_EVENT,
						"destroyed object cannot be null"
					);
					goto cleanup;
				}
				if (DestroyedId && !AcquireObject(Client, DestroyedId, nullptr))
					Words[WI - 1] = 0;
				break;
			default: Assert(false);
		}

		if (WI > Event->WordCount) {
			EventArgError(
				Client,
				Event,
				AI,
				WL_CLIENT_ERROR_BAD_EVENT,
				"event data is larger than its size of %u bytes",
				Event->WordCount * sizeof(wl_uint)
			);
			goto cleanup;
		}
	}

	if (Event->ObjectId == MIN_CLIENT_OBJECT_ID) {
		switch (Event->Opcode) {
			case 0 : Disconnect(Client); break;
			case 1 : FreeObjectId(Client, Event->Data[0]); break;
			default: Assert(false);
		}
	}

	DebugEvent(Client, WL_DEBUG_EVENT_RECEIVED, Event);

	Client->PartialEvent = nullptr;
	return Event;

cleanup:
	for (
		usize I = 1, BI = 0, CI = 0, WI = 0; BI < AI && I < Format.Length;
		I++, BI++
	)
	{
		char C		  = Format.Text[I];
		bool Nullable = I < Format.Length - 1 && Format.Text[I + 1] == '?';
		if (Nullable) I++;

		switch (C) {
			case 'i': WI++; break;
			case 'u': WI++; break;
			case 'r': WI++; break;
			case 'f': break;
			case 's':
				usize StringLength = Words[WI++];
				WI += ALIGN_UP(StringLength, sizeof(wl_uint)) / sizeof(wl_uint);
				break;
			case 'a':
				usize ArraySize = Words[WI++];
				WI += ALIGN_UP(ArraySize, sizeof(wl_uint)) / sizeof(wl_uint);
				break;
			case 'n':
				const wl_interface *Interface =
					Event->Interface->Events[Event->Opcode].Constructors[CI++];
				if (!Interface) {
					usize NameLength = Words[WI++];
					WI +=
						ALIGN_UP(NameLength, sizeof(wl_uint)) / sizeof(wl_uint);
					BI++;
					if (BI >= AI) break;
					WI++;
					BI++;
					if (BI >= AI) break;
				}

				u32 NewId = Words[WI++];
				if (NewId) {
					ReleaseObject(Client, NewId, true);
					ReleaseObject(Client, NewId, false);
				}
				break;
			case 'o':
				u32 ObjectId = Words[WI++];
				if (ObjectId) ReleaseObject(Client, ObjectId, false);
				break;
			case 'd':
				u32 DestroyedId = Words[WI++];
				if (DestroyedId) ReleaseObject(Client, DestroyedId, false);
				break;
			default: Assert(false);
		}
	}

	if (Event->ObjectId) ReleaseObject(Client, Event->ObjectId, false);

	wl_file *Files		 = (wl_file *) (Event->Data + Event->WordCount);
	usize	 FilesNeeded = Client->EventFileBytesNeeded / sizeof(wl_file);
	for (usize I = 0; I < Event->FileCount - FilesNeeded; I++)
		Sys_Close(Files[I]);

	Heap_FreeA(Event);

	Client->PartialEvent   = nullptr;
	Client->BadEventBuffer = true;
	return nullptr;
}

#if defined(_X64)

static usize
GetCallHandlerStackSize(event *Event)
{
	usize RegsSize	= 6 * sizeof(usize);
	usize StackSize = RegsSize;

	string Format = Event->Interface->Events[Event->Opcode].Format;
	for (usize I = 0, RO = 0; I < Format.Length; I++) {
		char C = Format.Text[I];
		if (I < Format.Length - 1 && Format.Text[I + 1] == '?') I++;

		usize ArgSize = ALIGN_UP(GetArgSize(C), sizeof(usize));
		if (ArgSize <= 2 * sizeof(usize) && ArgSize + RO <= RegsSize)
			RO += ArgSize;
		else StackSize += ArgSize;
	}

	return ALIGN_UP(StackSize, sizeof(usize)) | sizeof(usize);
}

used void
FillCallHandlerStack(client *Client, event *Event, void *Stack)
{
	usize RegsSize = 6 * sizeof(usize);

	string Format = Event->Interface->Events[Event->Opcode].Format;
	for (
		usize I = 0, CI = 0, WI = 0, FI = 0, RO = 0, SO = RegsSize;
		I < Format.Length;
		I++
	)
	{
		char C = Format.Text[I];
		if (I < Format.Length - 1 && Format.Text[I + 1] == '?') I++;

		usize  ArgSize = ALIGN_UP(GetArgSize(C), sizeof(usize));
		usize *Data;
		if (ArgSize <= 2 * sizeof(usize) && ArgSize + RO <= RegsSize) {
			Data  = (usize *) ((u08 *) Stack + RO);
			RO	 += ArgSize;
		} else {
			Data  = (usize *) ((u08 *) Stack + SO);
			SO	 += ArgSize;
		}

		if (I) GetArgData(Client, Event, &CI, &WI, &FI, C, Data);
		else *(wl_object **) Data = &GetObject(Client, Event->ObjectId)->Wl;
	}
}

extern void
CallHandler(client *Client, event *Event, usize StackSize, const void *Handler);

__asm__(
	".intel_syntax noprefix				\n"
	".pushsection .text					\n"
	".global CallHandler				\n"
	".hidden CallHandler				\n"
	".type CallHandler, @function		\n"
	"CallHandler:						\n"
	"	push rbp						\n"
	"	mov  rbp, rsp					\n"
	"	push rcx						\n"
	"	sub  rsp, rdx					\n"
	"	mov  rdx, rsp					\n"
	"	call FillCallHandlerStack		\n"
	"	pop  rdi						\n"
	"	pop  rsi						\n"
	"	pop  rdx						\n"
	"	pop  rcx						\n"
	"	pop  r8							\n"
	"	pop  r9							\n"
	"	call [rbp - 8]					\n"
	"	leave							\n"
	"	ret								\n"
	".size CallHandler, . - CallHandler	\n"
	".popsection						\n"
	".att_syntax prefix					\n"
);

#endif

void
HandleEvent(client *Client, event *Event)
{
	Assert(Client);
	Assert(Event);

	const void *Handler = nullptr;
	object	   *Object	= nullptr;

	if (Event->ObjectId) {
		bool IsDisplay = Event->ObjectId == MIN_CLIENT_OBJECT_ID;
		Object		   = GetObject(Client, Event->ObjectId);
		if (Object && (IsConnected(Client) || IsDisplay))
			Handler = AtomicFetch(&Object->Wl.Events[Event->Opcode]);
	}

	if (Handler) {
		DebugEvent(Client, WL_DEBUG_EVENT_HANDLED, Event);
		usize StackSize = GetCallHandlerStackSize(Event);
		CallHandler(Client, Event, StackSize, Handler);
		DestroyEvent(Client, Event, true, true);
		return;
	}

	DebugEvent(
		Client,
		Object ? WL_DEBUG_EVENT_UNHANDLED : WL_DEBUG_EVENT_DROPPED_BY_OBJECT,
		Event
	);
	DestroyEvent(Client, Event, true, false);
}
