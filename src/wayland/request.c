/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "request.h"

#include "client.h"
#include "object.h"

#include <platform/linux/linux.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <util/string.h>
#include <wayland.h>

static void
DestroyRequest(request *Request)
{
	Assert(Request);
	if (!Request->IsInitialized) return;
	Request->IsInitialized = false;

	if (Request->IsDirect) Heap_FreeA(Request->Words);
	for (usize I = 0; I < Request->FileCount; I++) Sys_Close(Request->Files[I]);
}

static void
RequestError(request *Request, wl_client_error Code, char *Format, ...)
{
	DestroyRequest(Request);
	Stack_Push();
	va_list Args;
	VA_Start(Args, Format);
	ClientErrorV(
		Request->Object,
		Code,
		true,
		FStringL(
			"in request %s: %s",
			Request->Object->Wl.Interface->Requests[Request->Opcode].Name,
			CString(Format)
		),
		Args
	);
	VA_End(Args);
	Stack_Pop();
}

static void
RequestArgError(
	request		   *Request,
	usize			ArgIndex,
	wl_client_error Code,
	char		   *Format,
	...
)
{
	DestroyRequest(Request);
	Stack_Push();
	va_list Args;
	VA_Start(Args, Format);
	ClientErrorV(
		Request->Object,
		Code,
		true,
		FStringL(
			"in request %s, argument %zu: %s",
			Request->Object->Wl.Interface->Requests[Request->Opcode].Name,
			ArgIndex + 1,
			CString(Format)
		),
		Args
	);
	VA_End(Args);
	Stack_Pop();
}

static bool
MaybeCompact(request *Request, u16 WordCount, u16 FileCount)
{
	Assert(Request);
	client *Client = Request->Client;

	u08 *RequestWordsEnd =
		(u08 *) (Request->Words + Request->WordCount + WordCount);
	u08 *RequestFilesEnd =
		(u08 *) (Request->Files + Request->FileCount + FileCount);
	u08 *ClientWordsEnd = Client->OutData + sizeof(Client->OutData);
	u08 *ClientFilesEnd = Client->OutFilesData + sizeof(Client->OutFilesData);
	if (RequestWordsEnd <= ClientWordsEnd && RequestFilesEnd <= ClientFilesEnd)
		return true;

	if (Request->IsDirect) {
		Assert(RequestFilesEnd <= ClientFilesEnd);
		return true;
	}

	if (Client->OutDataSize) {
		u16 OldFilesSize = Client->OutFiles.Length;
		u16 OldDataSize	 = Client->OutDataSize;

		if (!FlushInternal(Client, Client->OutData)) return false;

		if (OldFilesSize != Client->OutFiles.Length) {
			Assert(Client->OutFiles.Length == sizeof(sys_cmsghdr));
			Mem_Cpy(
				Client->OutFiles.Data,
				Request->Files,
				Request->FileCount * sizeof(wl_file)
			);
			Request->Files = (wl_file *) Client->OutFiles.Data;
			RequestFilesEnd =
				(u08 *) (Request->Files + Request->FileCount + FileCount);
		}

		if (OldDataSize != Client->OutDataSize) {
			wl_uint *OutWords =
				(wl_uint *) &Client->OutData[Client->OutDataSize];
			Mem_Cpy(
				OutWords,
				Request->Words,
				Request->WordCount * sizeof(wl_uint)
			);
			Request->Words = OutWords;
			RequestWordsEnd =
				(u08 *) (Request->Words + Request->WordCount + WordCount);
		}
	}

	Assert(RequestFilesEnd <= ClientFilesEnd);

	if (RequestWordsEnd > ClientWordsEnd) {
		Request->IsDirect = true;
		wl_uint *OldWords = Request->Words;
		Request->Words	  = Heap_AllocateA(Client->Heap, MAX_REQUEST_SIZE);
		Mem_Cpy(Request->Words, OldWords, Request->WordCount * sizeof(wl_uint));
	}

	return true;
}

static bool
WriteWords(request *Request, usize Size, void *Data)
{
	Assert(Request);
	Assert(!Size || Data);
	if (!Request->IsInitialized) return true;

	usize Count = ALIGN_UP(Size, sizeof(wl_uint)) / sizeof(wl_uint);
	if (!Count) return true;

	if ((usize) Request->WordCount + Count > MAX_REQUEST_WORDS) {
		Disconnect(Request->Client);
		DestroyRequest(Request);
		Request->IsTooLarge = true;
		return false;
	}

	if (!MaybeCompact(Request, Count, 0)) {
		DestroyRequest(Request);
		return false;
	}

	Request->Words[Request->WordCount + Count - 1] = 0;
	Mem_Cpy(&Request->Words[Request->WordCount], Data, Size);
	Request->WordCount += Count;
	return true;
}

static bool
WriteWord(request *Request, wl_uint Word)
{ return WriteWords(Request, sizeof(Word), &Word); }

static bool
WriteFile(request *Request, wl_file File)
{
	Assert(Request);

	sys_fd Result = Sys_Fcntl(File, SYS_F_DUPFD_CLOEXEC, 0);
	if (Result < 0) {
		Disconnect(Request->Client);
		DestroyRequest(Request);
		return false;
	}

	if (!Request->IsInitialized) {
		Sys_Close(Result);
		return true;
	}

	if (!MaybeCompact(Request, 0, 1)) {
		Sys_Close(Result);
		DestroyRequest(Request);
		return true;
	}

	Request->Files[Request->FileCount++] = Result;
	return true;
}

static request
BeginRequest(const object *Object, u16 Opcode)
{
	Assert(Object);
	client *Client = ObjectClient(Object);

	Platform_LockMutex(&Client->OutLock);
	request Request = {};
	Request.Client	= Client;
	Request.Object	= Object;
	Request.Opcode	= Opcode;

	if (IsConnected(Client)) {
		Request.IsInitialized = true;
		Request.Words = (wl_uint *) (Client->OutData + Client->OutDataSize);
		Request.Files =
			(wl_file *) (Client->OutFilesData + Client->OutFiles.Length);
	}

	WriteWord(&Request, Object->Wl.Id);
	WriteWord(&Request, Opcode);

	return Request;
}

static void
EndRequest(request *Request)
{
	Assert(Request);
	client *Client = Request->Client;

	if (Request->IsInitialized) {
		Request->Words[1] |= (Request->WordCount * sizeof(wl_uint)) << 16;

		Assert(
			Request->IsDirect
			|| Client->OutData + Client->OutDataSize == (u08 *) Request->Words
		);
		Assert(
			Client->OutFilesData + Client->OutFiles.Length
			== (u08 *) Request->Files
		);
		Client->OutDataSize		+= Request->WordCount * sizeof(wl_uint);
		Client->OutFiles.Length += Request->FileCount * sizeof(wl_file);

		if (Request->IsDirect) {
			FlushInternal(Client, Request->Words);
			Heap_FreeA(Request->Words);
		}

		Request->IsInitialized = false;
	}

	Platform_UnlockMutex(&Client->OutLock);
}

static void
HandleRequestV(const object *Object, u16 Opcode, va_list Args)
{
	Assert(Object);
	Assert(Object->Wl.Interface);
	Assert(Object->Wl.Interface->Requests);
	Assert(Opcode < Object->Wl.Interface->RequestCount);

	const wl_interface_method *Method = &Object->Wl.Interface->Requests[Opcode];

	client *Client	= ObjectClient(Object);
	request Request = BeginRequest(Object, Opcode);

	if (Method->Since > Object->Wl.Version)
		RequestError(
			&Request,
			WL_CLIENT_ERROR_VERSION_NOT_SUPPORTED,
			"request does not exist until v%u",
			Method->Since
		);
	if (Method->Until < Object->Wl.Version)
		RequestError(
			&Request,
			WL_CLIENT_ERROR_VERSION_NOT_SUPPORTED,
			"request does not exist after v%u",
			Method->Until
		);

	for (usize I = 1, CI = 0, AI = 0; I < Method->Format.Length; I++, AI++) {
		char C = Method->Format.Text[I];
		bool Nullable =
			I < Method->Format.Length - 1 && Method->Format.Text[I + 1] == '?';
		switch (C) {
			case 'i': WriteWord(&Request, VA_Next(Args, wl_int)); break;
			case 'u': WriteWord(&Request, VA_Next(Args, wl_uint)); break;
			case 'r': WriteWord(&Request, VA_Next(Args, wl_fixed)); break;

			case 'f':
				wl_file File = VA_Next(Args, wl_file);
				if (!WriteFile(&Request, File))
					RequestArgError(
						&Request,
						AI,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"file must be an open and valid file descriptor, not "
						"%d",
						File
					);
				break;

			case 's':
				if (Nullable) I++;
				string String = VA_Next(Args, string);

				if (!String.Text) {
					if (!Nullable)
						RequestArgError(
							&Request,
							AI,
							WL_CLIENT_ERROR_INVALID_ARGUMENT,
							"string cannot be null"
						);

					if (String.Length)
						RequestArgError(
							&Request,
							AI,
							WL_CLIENT_ERROR_INVALID_ARGUMENT,
							"string is null with a non-zero length of %zu",
							String.Length
						);

					WriteWord(&Request, 0);
					break;
				}

				if (!String.Length) {
					WriteWord(&Request, 1);
					WriteWord(&Request, 0);
					break;
				}

				usize NullByteIndex = String_FindCharFromLeft(String, 0);
				if (NullByteIndex != USIZE_MAX)
					RequestArgError(
						&Request,
						AI,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"string has an internal null byte at index %zu in %s",
						NullByteIndex,
						String
					);

				if (String.Encoding == STRING_ENCODING_ASCII
					|| String.Encoding == STRING_ENCODING_UTF8)
				{
					WriteWord(&Request, String.Length + 1);
					WriteWords(&Request, String.Length, String.Text);
					if (String.Length % 4 == 0) WriteWord(&Request, 0);
					break;
				}

				usize Length =
					String_GetTranscodedLength(String, STRING_ENCODING_UTF8);
				WriteWord(&Request, Length + 1);

				wl_uint Buffer[2] = {};
				usize	Offset	  = 0;
				while (String.Length) {
					u32	   C = String_NextCodepoint(&String);
					string B = CLEString(
						(c08 *) Buffer + Offset,
						sizeof(Buffer) - Offset,
						STRING_ENCODING_UTF8
					);
					Offset += String_WriteCodepoint(B, C);
					Assert(Offset <= sizeof(Buffer));
					if (Offset >= sizeof(Buffer[0])) {
						WriteWord(&Request, Buffer[0]);
						Buffer[0]  = Buffer[1];
						Buffer[1]  = 0;
						Offset	  -= sizeof(Buffer[0]);
					}
				}
				WriteWord(&Request, Buffer[0]);
				break;

			case 'a':
				wl_array Array = VA_Next(Args, wl_array);
				if (!Array.Data) {
					if (Array.Size)
						RequestArgError(
							&Request,
							AI,
							WL_CLIENT_ERROR_INVALID_ARGUMENT,
							"array is null with a non-zero size of %u",
							Array.Size
						);
					WriteWord(&Request, 0);
				} else {
					WriteWord(&Request, Array.Size);
					WriteWords(&Request, Array.Size, Array.Data);
				}
				break;

			case 'n':
				Assert(Method->Constructors);
				const wl_interface *Ctor	  = Method->Constructors[CI++];
				const wl_interface *Interface = Ctor;
				u32					Version	  = 0;
				if (!Ctor) {
					Interface = VA_Next(Args, const wl_interface *);
					if (!Interface)
						RequestArgError(
							&Request,
							AI,
							WL_CLIENT_ERROR_INVALID_ARGUMENT,
							"interface cannot be null"
						);
					Version	 = VA_Next(Args, wl_uint);
					AI		+= 2;
				}
				wl_object **New = VA_Next(Args, wl_object **);
				if (!New) {
					RequestArgError(
						&Request,
						AI,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"constructed object out-param cannot be null"
					);
				} else if (Interface) {
					object *NewObject =
						CreateChildObject(Object, Interface, Version, 0);
					*New = &NewObject->Wl;
					if (!Ctor) {
						WriteWord(&Request, (*New)->Interface->Name.Length + 1);
						WriteWords(
							&Request,
							(*New)->Interface->Name.Length,
							(*New)->Interface->Name.Text
						);
						if ((*New)->Interface->Name.Length % 4 == 0)
							WriteWord(&Request, 0);
						WriteWord(&Request, (*New)->Version);
					}
					WriteWord(&Request, (*New)->Id);
				} else {
					*New = nullptr;
				}
				break;

			case 'o':
				if (Nullable) I++;
				const wl_object *WlObject = VA_Next(Args, const wl_object *);
				if (!Nullable && !WlObject)
					RequestArgError(
						&Request,
						AI,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"object cannot be null"
					);
				if (WlObject && ObjectClient(ToObject(WlObject)) != Client)
					RequestArgError(
						&Request,
						AI,
						WL_CLIENT_ERROR_CROSSED_DISPLAYS,
						"object cannot belong to another display"
					);
				WriteWord(&Request, WlObject ? WlObject->Id : 0);
				break;

			case 'd':
				if (Nullable) I++;
				wl_object *Destroyed = VA_Next(Args, wl_object *);
				if (!Nullable && !Destroyed)
					RequestArgError(
						&Request,
						AI,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"destructed object cannot be null"
					);
				bool CrossDisplay =
					Destroyed && ObjectClient(ToObject(Destroyed)) != Client;
				if (CrossDisplay)
					RequestArgError(
						&Request,
						AI,
						WL_CLIENT_ERROR_CROSSED_DISPLAYS,
						"destructed object cannot belong to another display"
					);
				WriteWord(&Request, Destroyed ? Destroyed->Id : 0);
				if (Destroyed && !CrossDisplay)
					DestroyObject(ToObjectMut(Destroyed), true);
				break;

			default: Assert(false);
		}
	}

	if (Request.IsTooLarge)
		RequestError(
			&Request,
			WL_CLIENT_ERROR_REQUEST_TOO_LARGE,
			"requests cannot be larger than %#x bytes",
			MAX_REQUEST_SIZE
		);

	EndRequest(&Request);
}

void
HandleRequest(const object *Object, u16 Opcode, ...)
{
	va_list List;
	VA_Start(List, Opcode);
	HandleRequestV(Object, Opcode, List);
	VA_End(List);
}

void
HandleDestroy(object *Object, u16 Opcode, ...)
{
	va_list List;
	VA_Start(List, Opcode);
	HandleRequestV(Object, Opcode, List);
	DestroyObject(Object, true);
	VA_End(List);
}
