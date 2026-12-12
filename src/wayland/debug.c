/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "debug.h"

#include "client.h"
#include "event.h"
#include "object.h"
#include "request.h"

#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/string.h>
#include <wayland.h>
#include <wayland/core.h>

static string
TruncateString(string String, usize Limit)
{
	Assert(Limit > 3);

	string End;
	bool   ShouldTrunc = false;
	STRING_FOREACH (I, C, Cursor, String) {
		if (I == Limit - 3) End = Cursor;
		if (I >= Limit) {
			ShouldTrunc = true;
			break;
		}
	}
	if (!ShouldTrunc) return String;

	string Trunc = String;
	Trunc.Length = (usize) End.Text - (usize) Trunc.Text;
	return FString(STR8("%s..."), Trunc);
}

void
DebugRequest(
	client		  *Client,
	wl_debug_kind  Kind,
	const request *Request,
	va_list		   Args
)
{
	Assert(!(Kind & ~WL_DEBUG_REQUEST));

	wl_debug_kind Mask = AtomicFetch(&Client->DebugMask);
	if (!(Mask & Kind)) return;

	wl_debug_callback HandleDebug = AtomicFetch(&Client->HandleDebug);
	if (!HandleDebug) return;

	Stack_Push();

	string Format	= Request->Method->Format;
	usize  ArgCount = 0;
	for (usize I = 1; I < Format.Length; I++) {
		if (I < Format.Length - 1 && Format.Text[I + 1] == '?') I++;
		ArgCount++;
	}

	string *ArgStrings	= Stack_Allocate(ArgCount * sizeof(string));
	usize	TotalLength = 0;

	for (usize I = 1, AI = 0, CI = 0; I < Format.Length; I++, AI++) {
		char C = Format.Text[I];
		if (I < Format.Length - 1 && Format.Text[I + 1] == '?') I++;
		switch (C) {
			case 'i':
				ArgStrings[AI] = FStringL("%i", VA_Next(Args, wl_int));
				break;
			case 'u':
				ArgStrings[AI] = FStringL("%u", VA_Next(Args, wl_uint));
				break;
			case 'r':
				wl_fixed Fixed = VA_Next(Args, wl_fixed);
				ArgStrings[AI] = FStringL("%f", WlFixedToR64(Fixed));
				break;
			case 'f':
				ArgStrings[AI] = FStringL("fd %d", VA_Next(Args, wl_file));
				break;
			case 's':
				string String = VA_Next(Args, wl_string);
				if (!String.Text && !String.Length) {
					ArgStrings[AI] = STR("null");
				} else if (String.Length <= 64) {
					ArgStrings[AI] = FString(STR8("\"%s\""), String);
				} else {
					string Trunc = TruncateString(String, 64);
					ArgStrings[AI] =
						FString(STR8("[%zu] \"%s\""), Trunc, String.Length);
				}
				break;
			case 'a':
				wl_array Array = VA_Next(Args, wl_array);
				// TODO: Preview some values?
				ArgStrings[AI] = FStringL("[%u] { ... }", Array.Size);
				break;
			case 'n':
				const wl_interface *Interface =
					Request->Method->Constructors[CI++];
				if (!Interface) {
					VA_Next(Args, const wl_interface *);
					VA_Next(Args, wl_uint);
				}
				wl_object **New = VA_Next(Args, wl_object **);
				if (!New || !*New) ArgStrings[AI] = STR("new null");
				else
					ArgStrings[AI] = FString(
						STR8("new %sv%u@%u"),
						TruncateString((*New)->Interface->Name, 128),
						(*New)->Version,
						(*New)->Id
					);
				break;
			case 'o':
				const wl_object *Object = VA_Next(Args, const wl_object *);
				if (!Object) ArgStrings[AI] = STR("null");
				else
					ArgStrings[AI] = FString(
						STR8("%sv%u@%u"),
						TruncateString(Object->Interface->Name, 128),
						Object->Version,
						Object->Id
					);
				break;
			case 'd':
				wl_object *Destroyed = VA_Next(Args, wl_object *);
				if (!Destroyed) ArgStrings[AI] = STR("~null");
				else
					ArgStrings[AI] = FString(
						STR8("~%sv%u@%u"),
						TruncateString(Destroyed->Interface->Name, 128),
						Destroyed->Version,
						Destroyed->Id
					);
				break;
			default: Assert(false);
		}
		TotalLength += ArgStrings[AI].Length;
	}

	TotalLength			   += 2 * (ArgCount - 1);
	string FormattedArgs	= LString(TotalLength);
	FormattedArgs.Encoding	= STRING_ENCODING_UTF8;

	for (usize I = 0, O = 0; I < ArgCount; I++) {
		if (I) {
			Mem_Cpy(FormattedArgs.Text + O, ", ", 2);
			O += 2;
		}
		Mem_Cpy(
			FormattedArgs.Text + O,
			ArgStrings[I].Text,
			ArgStrings[I].Length
		);
		O += ArgStrings[I].Length;
		Mem_Cpy(FormattedArgs.Text + O, ", ", 2);
		O += 2;
	}

	HandleDebug(
		ClientDisplay(Client),
		Kind,
		Request->Object->Wl.Interface,
		Request->Object->Wl.Id,
		Request->Object->Wl.Version,
		Request->Method,
		FormattedArgs
	);

	Stack_Pop();
}

void
DebugEvent(client *Client, wl_debug_kind Kind, event *Event)
{
	Assert(!(Kind & ~WL_DEBUG_EVENT));

	wl_debug_kind Mask = AtomicFetch(&Client->DebugMask);
	if (!(Mask & Kind)) return;

	wl_debug_callback HandleDebug = AtomicFetch(&Client->HandleDebug);
	if (!HandleDebug) return;

	Stack_Push();

	const wl_interface_method *Method =
		&Event->Interface->Events[Event->Opcode];
	string Format	= Method->Format;
	usize  ArgCount = 0;
	for (usize I = 1; I < Format.Length; I++) {
		if (I < Format.Length - 1 && Format.Text[I + 1] == '?') I++;
		ArgCount++;
	}

	wl_uint *Words = Event->Data;
	wl_file *Files = (wl_file *) (Event->Data + Event->WordCount);

	string *ArgStrings	= Stack_Allocate(ArgCount * sizeof(string));
	usize	TotalLength = 0;

	for (
		usize I = 1, AI = 0, CI = 0, WI = 0, FI = 0; I < Format.Length;
		I++, AI++
	)
	{
		char C = Format.Text[I];
		if (I < Format.Length - 1 && Format.Text[I + 1] == '?') I++;
		switch (C) {
			case 'i': ArgStrings[AI] = FStringL("%d", Words[WI++]); break;
			case 'u': ArgStrings[AI] = FStringL("%u", Words[WI++]); break;
			case 'r':
				s32 Fixed	   = Words[WI++];
				ArgStrings[AI] = FStringL(
					"%f",
					WlFixedToR64(WlFixed(Fixed >> 8, Fixed & 0xFF))
				);
				break;
			case 'f': ArgStrings[AI] = FStringL("fd %d", Files[FI++]); break;
			case 's':
				usize StringLength = Words[WI++];
				void *StringText   = &Words[WI];
				WI += ALIGN_UP(StringLength, sizeof(wl_uint)) / sizeof(wl_uint);

				string String = NString();
				if (StringLength)
					String = CLEString(
						StringText,
						StringLength - 1,
						STRING_ENCODING_UTF8
					);

				if (!String.Text && !String.Length) {
					ArgStrings[AI] = STR("null");
				} else if (String.Length <= 64) {
					ArgStrings[AI] = FString(STR8("\"%s\""), String);
				} else {
					string Trunc = TruncateString(String, 64);
					ArgStrings[AI] =
						FString(STR8("[%zu] \"%s\""), Trunc, String.Length);
				}
				break;
			case 'a':
				usize ArraySize = Words[WI++];
				WI += ALIGN_UP(ArraySize, sizeof(wl_uint)) / sizeof(wl_uint);
				ArgStrings[AI] = FStringL("[%u] { ... }", ArraySize);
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
				u32		NewId = Words[WI++];
				object *New	  = GetObject(Client, NewId);
				if (!New) {
					ArgStrings[AI] = STR("new null");
				} else {
					ArgStrings[AI] = FString(
						STR8("new %sv%u@%u"),
						TruncateString(New->Wl.Interface->Name, 128),
						New->Wl.Version,
						New->Wl.Id
					);
				}
				break;
			case 'o':
				u32		ObjectId = Words[WI++];
				object *Object	 = GetObject(Client, ObjectId);
				if (!Object) {
					ArgStrings[AI] = STR("null");
				} else {
					ArgStrings[AI] = FString(
						STR8("%sv%u@%u"),
						TruncateString(Object->Wl.Interface->Name, 128),
						Object->Wl.Version,
						Object->Wl.Id
					);
				}
				break;
			case 'd':
				u32		DestroyedId = Words[WI++];
				object *Destroyed	= GetObject(Client, DestroyedId);
				if (!Destroyed) {
					ArgStrings[AI] = STR("~null");
				} else {
					ArgStrings[AI] = FString(
						STR8("~%sv%u@%u"),
						TruncateString(Destroyed->Wl.Interface->Name, 128),
						Destroyed->Wl.Version,
						Destroyed->Wl.Id
					);
				}
				break;
			default: Assert(false);
		}
	}

	TotalLength			   += 2 * (ArgCount - 1);
	string FormattedArgs	= LString(TotalLength);
	FormattedArgs.Encoding	= STRING_ENCODING_UTF8;

	for (usize I = 0, O = 0; I < ArgCount; I++) {
		if (I) {
			Mem_Cpy(FormattedArgs.Text + O, ", ", 2);
			O += 2;
		}
		Mem_Cpy(
			FormattedArgs.Text + O,
			ArgStrings[I].Text,
			ArgStrings[I].Length
		);
		O += ArgStrings[I].Length;
	}

	object *Object = GetObject(Client, Event->ObjectId);
	HandleDebug(
		ClientDisplay(Client),
		Kind,
		Event->Interface,
		Event->ObjectId,
		Object ? Object->Wl.Version : 0,
		Method,
		FormattedArgs
	);

	Stack_Pop();
}
