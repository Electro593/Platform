/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "shared.h"
#include "util/intrin.h"
#include "util/string.h"
#include "wayland/protocol/wire.h"
#include "wayland/method.h"
#include "wayland/object.h"

static void
NullArgError(object *Object, u16 Opcode, usize ArgIndex)
{
	RequestArgError(
		Object,
		Opcode,
		ArgIndex,
		CStringL("Argument cannot be null.")
	);
}

method
PrepareRequestV(object *Object, u16 Opcode, va_list Args)
{
	wl_method Method = *RequestMethod(Object, Opcode);

	usize J = 0;
	for (usize I = 0; I < Method.ArgCount; I++) {
		wl_arg *Arg = &Method.Args[I];
		switch (Arg->Type) {
			case WL_ARG_TYPE_INT  : Arg->Int = VA_Next(Args, wl_int); break;
			case WL_ARG_TYPE_UINT : Arg->Uint = VA_Next(Args, wl_uint); break;
			case WL_ARG_TYPE_FIXED: Arg->Fixed = VA_Next(Args, wl_fixed); break;
			case WL_ARG_TYPE_FILE : Arg->File = VA_Next(Args, wl_file); break;
			case WL_ARG_TYPE_STRING:
				Arg->String = VA_Next(Args, wl_string);
				if (!Arg->String.Text && !Arg->Nullable)
					NullArgError(Object, &Method, J);
				if (String_FindCharFromLeft(Arg->String, 0) >= 0)
					ArgError(
						Object,
						&Method,
						J,
						CStringL("Argument cannot have internal null bytes.")
					);
				break;
			case WL_ARG_TYPE_ARRAY: Arg->Array = VA_Next(Args, wl_array); break;
			case WL_ARG_TYPE_NEW:
				wl_interface *Interface = Arg->Interface;
				if (!Interface) Interface = VA_Next(Args, wl_interface *);
				if (!Interface) NullArgError(Object, &Method, J);
				J++;

				Arg->New = VA_Next(Args, wl_object **);
				if (!Arg->New) NullArgError(Object, &Method, J);
				*Arg->New =
					ObjectToWlObject(CreateObject(Interface, Object, 0));
				break;
			case WL_ARG_TYPE_OBJECT:
				Arg->Object = VA_Next(Args, wl_object *);
				if (!Arg->Object && !Arg->Nullable)
					NullArgError(Object, &Method, J);
				break;
		}
		J++;
	}

	return (method){
		.Object = Object,
		.Opcode = Opcode,
		.Method = Method,
	};
}

method
DeserializeEvent(message Message)
{
	object	 *Object = Message.Object;
	u16		  Opcode = Message.Opcode;
	wl_method Method = *RequestMethod(Object, Opcode);

	for (usize I = 0; I < Method.ArgCount; I++) {
		wl_arg *Arg = &Method.Args[I];
		switch (Arg->Type) {
			case WL_ARG_TYPE_INT: Arg->Int = (wl_int) NextWord(&Message); break;
			case WL_ARG_TYPE_UINT:
				Arg->Uint = (wl_uint) NextWord(&Message);
				break;
			case WL_ARG_TYPE_FIXED:
				Arg->Fixed = (wl_fixed) NextWord(&Message);
				break;
			case WL_ARG_TYPE_FILE: Arg->File = NextFile(&Message); break;
			case WL_ARG_TYPE_STRING:
				u32	 StrSize = NextWord(&Message);
				u32 *StrData = StrSize ? NextSpan(&Message, StrSize) : NULL;
				Assert(StrData || Arg->Nullable);
				Arg->String =
					CLEString(StrData, StrSize - 1, STRING_ENCODING_UTF8);
				break;
			case WL_ARG_TYPE_ARRAY:
				u32	 ArrSize = NextWord(&Message);
				u32 *ArrData = ArrSize ? NextSpan(&Message, ArrSize) : NULL;
				Arg->Array	 = WlArray(ArrSize, ArrData);
				break;
			case WL_ARG_TYPE_NEW:
				Assert(Arg->Interface);
				u32 NewId = NextWord(&Message);
				*Arg->New = ObjectToWlObject(
					CreateObject(Arg->Interface, Object, NewId)
				);
				break;
			case WL_ARG_TYPE_OBJECT:
				Arg->Object = ObjectToWlObject(
					GetObject(Message.Object, NextWord(&Message))
				);
				Assert(Arg->Object || Arg->Nullable);
				break;
		}
	}

	return (method){
		.Object = Object,
		.Opcode = Opcode,
		.Method = Method,
	};
}

static u32
StringWordCount(wl_string String)
{ return 1 + (String.Text ? ((String.Length + 4) / 4) : 0); }

static void
WriteString(message *Message, wl_string String)
{
	Assert(String_FindCharFromLeft(String, 0) >= 0);

	if (!String.Text) {
		WriteWord(Message, 0);
		return;
	}

	WriteWord(Message, String.Length + 1);
	WriteSpan(Message, String.Length, (u32 *) String.Text);
	if (String.Length % 4 == 0) WriteWord(Message, 0);
}

static u32
ArrayWordCount(wl_array Array)
{ return 1 + ((Array.Size + 3) / 4); }

static void
WriteArray(message *Message, wl_array Array)
{
	WriteWord(Message, Array.Size);
	WriteSpan(Message, Array.Size, Array.Data);
}

static u32
NewWordCount(wl_interface *Interface, wl_object **New)
{
	if (Interface) return 1;
	object *Object = WlObjectToObject(*New);
	return 2 + StringWordCount(ObjectName(Object));
}

static void
WriteNew(message *Message, wl_interface *Interface, wl_object **New)
{
	object *Object = WlObjectToObject(*New);
	if (!Interface) {
		WriteString(Message, ObjectName(Object));
		WriteWord(Message, ObjectVersion(Object));
	}
	WriteWord(Message, ObjectId(Object));
}

static void
GetSerializedCounts(method Method, u32 *WordCountOut, u32 *FileCountOut)
{
	u32 WordCount = 0;
	u32 FileCount = 0;

	wl_method *InterfaceMethod = RequestMethod(Method.Object, Method.Opcode);

	for (usize I = 0; I < Method.Method.ArgCount; I++) {
		wl_arg *Arg = &Method.Method.Args[I];
		switch (Arg->Type) {
			case WL_ARG_TYPE_INT  : WordCount++; break;
			case WL_ARG_TYPE_UINT : WordCount++; break;
			case WL_ARG_TYPE_FIXED: WordCount++; break;
			case WL_ARG_TYPE_FILE : FileCount++; break;
			case WL_ARG_TYPE_STRING:
				WordCount += StringWordCount(Arg->String);
				break;
			case WL_ARG_TYPE_ARRAY:
				WordCount += ArrayWordCount(Arg->Array);
				break;
			case WL_ARG_TYPE_NEW:
				WordCount +=
					NewWordCount(InterfaceMethod->Args[I].Interface, Arg->New);
				break;
			case WL_ARG_TYPE_OBJECT: WordCount++; break;
		}
	}

	*WordCountOut = WordCount;
	*FileCountOut = FileCount;
}

message
SerializeRequest(method Method)
{
	u32 WordCount, FileCount;
	GetSerializedCounts(Method, &WordCount, &FileCount);

	message Message =
		CreateMessage(Method.Object, Method.Opcode, WordCount, FileCount);

	wl_method *InterfaceMethod = RequestMethod(Method.Object, Method.Opcode);

	for (usize I = 0; I < Method.Method.ArgCount; I++) {
		wl_arg *Arg = &Method.Method.Args[I];
		switch (Arg->Type) {
			case WL_ARG_TYPE_INT : WriteWord(&Message, (u32) Arg->Int); break;
			case WL_ARG_TYPE_UINT: WriteWord(&Message, (u32) Arg->Uint); break;
			case WL_ARG_TYPE_FIXED:
				WriteWord(&Message, (u32) Arg->Fixed);
				break;
			case WL_ARG_TYPE_FILE  : WriteFile(&Message, Arg->File); break;
			case WL_ARG_TYPE_STRING: WriteString(&Message, Arg->String); break;
			case WL_ARG_TYPE_ARRAY : WriteArray(&Message, Arg->Array); break;
			case WL_ARG_TYPE_NEW:
				WriteNew(
					&Message,
					InterfaceMethod->Args[I].Interface,
					Arg->New
				);
				break;
			case WL_ARG_TYPE_OBJECT:
				WriteWord(&Message, ObjectId(WlObjectToObject(Arg->Object)));
				break;
		}
	}

	return Message;
}

void
FinalizeMethod(method Method)
{
	for (usize I = 0; I < Method.Method.ArgCount; I++) {
		wl_arg *Arg = &Method.Method.Args[I];
		if (Arg->Type == WL_ARG_TYPE_OBJECT && Arg->Destructor)
			DestroyObject(WlObjectToObject(Arg->Object));
	}
}
