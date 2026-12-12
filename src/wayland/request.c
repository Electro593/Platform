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
#include "debug.h"
#include "object.h"
#include "timeout.h"

#include <platform/linux/linux.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <util/string.h>
#include <wayland.h>
#include <wayland/core.h>

static void
RequestError(request *Request, wl_client_error Code, char *Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);
	Stack_Push();
	ClientErrorV(
		Request->Client,
		Request->Object,
		Code,
		FStringL(
			"in %s.Requests->%s: %s",
			Request->Object->Wl.Interface->Name,
			Request->Method->Name,
			CString(Format)
		),
		Args
	);
	Stack_Pop();
	VA_End(Args);
}

static void
RequestArgError(request *Request, wl_client_error Code, char *Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);
	Stack_Push();
	ClientErrorV(
		Request->Client,
		Request->Object,
		Code,
		FStringL(
			"in %s.Requests->%s, argument %zu: %s",
			Request->Object->Wl.Interface->Name,
			Request->Method->Name,
			Request->ArgIndex + 1,
			CString(Format)
		),
		Args
	);
	Stack_Pop();
	VA_End(Args);
}

static void
WriteWords(request *Request, usize DataSize, void *Data)
{
	Assert(Request);
	Assert(!DataSize || Data);

	client *Client = Request->Client;
	if (!DataSize || !IsConnected(Client)) return;

	usize Size		  = ALIGN_UP(DataSize, sizeof(wl_uint));
	usize BytesCopied = 0;

	while (Size) {
		if (Client->OutWordsSize == Client->BufferSize
			&& FlushInternal(Client, Request->Timeout) == -SYS_ECONNRESET)
			return;

		usize Capacity = Client->BufferSize - Client->OutWordsSize;
		if (!Capacity) {
			RequestArgError(
				Request,
				WL_CLIENT_ERROR_BUFFER_OVERFLOW,
				"could not make room in the output buffer for %zu bytes",
				Size
			);
			return;
		}

		usize BytesToWrite = Size;
		if (BytesToWrite > Capacity) BytesToWrite = Capacity;
		usize BytesToCopy = BytesToWrite;
		if (BytesToCopy > DataSize) BytesToCopy = DataSize;

		u08 *Words =
			Client->OutWords + Client->OutWordsBase + Client->OutWordsSize;
		Mem_Cpy(Words, (u08 *) Data + BytesCopied, BytesToCopy);
		Mem_Set(Words + BytesToCopy, 0, BytesToWrite - BytesToCopy);

		DataSize			 -= BytesToCopy;
		Size				 -= BytesToWrite;
		BytesCopied			 += BytesToCopy;
		Client->OutWordsSize += BytesToWrite;
	}
}

static void
WriteWord(request *Request, wl_uint Word)
{ WriteWords(Request, sizeof(Word), &Word); }

static void
WriteFile(request *Request, wl_file File, bool AllowOverflow)
{
	Assert(Request);
	client *Client = Request->Client;

	if (Request->FilesOverflowed) return;
	Request->FileCount++;
	if (Request->FileCountToSkip >= Request->FileCount) return;

	sys_fd Result = Sys_Fcntl(File, SYS_F_DUPFD_CLOEXEC, 0);
	if (Result < 0) {
		RequestArgError(
			Request,
			WL_CLIENT_ERROR_INVALID_ARGUMENT,
			"file must be an open and valid file descriptor, not %d",
			File
		);
		return;
	}

	if (!IsConnected(Client)) goto error;

	if (Client->BufferSize - Client->OutFilesSize < sizeof(wl_file)
		&& FlushInternal(Client, Request->Timeout) == -SYS_ECONNRESET)
		goto error;

	if (Client->BufferSize - Client->OutFilesSize < sizeof(wl_file)) {
		if (AllowOverflow) {
			Request->FilesOverflowed = Request->FileCount;
			goto error;
		}

		RequestArgError(
			Request,
			WL_CLIENT_ERROR_BUFFER_OVERFLOW,
			"could not make room in the output buffer for file descriptor %d",
			File
		);
		goto error;
	}

	u08 *Files = Client->OutFiles + Client->OutFilesBase + Client->OutFilesSize;
	Assert((usize) Files % sizeof(wl_file) == 0);

	*(wl_file *) Files	  = Result;
	Client->OutFilesSize += sizeof(wl_file);
	return;

error:
	Sys_Close(Result);
	return;
}

static usize
WriteFilesAndValidateV(request *Request, va_list Args)
{
	Assert(Request);
	usize WC = 2;

	bool TooLarge = false;

	u32 Since = Request->Method->Since;
	if (!Since) Since = 1;
	if (Since > Request->Object->Wl.Version)
		RequestError(
			Request,
			WL_CLIENT_ERROR_VERSION_NOT_SUPPORTED,
			"request does not exist until v%u",
			Since
		);

	u32 Until = Request->Method->Until;
	if (!Until) Until = Request->Object->Wl.Interface->MaxVersion;
	if (!Until) Until = Request->Object->Wl.Version;
	if (Until < Request->Object->Wl.Version)
		RequestError(
			Request,
			WL_CLIENT_ERROR_VERSION_NOT_SUPPORTED,
			"request does not exist after v%u",
			Until
		);

	string Format = Request->Method->Format;
	for (usize I = 1, CI = 0; I < Format.Length; I++) {
		char C		  = Format.Text[I];
		bool Nullable = I < Format.Length - 1 && Format.Text[I + 1] == '?';
		if (Nullable) I++;

		switch (C) {
			case 'i':
				VA_Next(Args, wl_int);
				WC++;
				break;

			case 'u':
				VA_Next(Args, wl_uint);
				WC++;
				break;

			case 'r':
				wl_fixed Fixed = VA_Next(Args, wl_fixed);
				WC++;

				if (Fixed.Whole < -0xFFFFFF - 1 || Fixed.Whole > 0xFFFFFF)
					RequestArgError(
						Request,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"fixed has whole value %d, which needs more than 24 "
						"bits of precision",
						Fixed.Whole
					);

				break;

			case 'f': WriteFile(Request, VA_Next(Args, wl_file), true); break;

			case 's':
				string String = VA_Next(Args, string);
				WC++;

				if (!String.Text && !Nullable)
					RequestArgError(
						Request,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"string cannot be null"
					);

				if (!String.Text && String.Length)
					RequestArgError(
						Request,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"string is null with a non-zero length of %zu",
						String.Length
					);

				usize NullByteIndex = String_FindCharFromLeft(String, 0);
				if (NullByteIndex != USIZE_MAX)
					RequestArgError(
						Request,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"string has an internal null byte at index %zu in "
						"%s",
						NullByteIndex,
						String
					);

				usize StringLength = String.Length;
				if (String.Encoding != STRING_ENCODING_ASCII
					&& String.Encoding != STRING_ENCODING_UTF8)
					StringLength = String_GetTranscodedLength(
						String,
						STRING_ENCODING_UTF8
					);
				if (String.Text) StringLength++;

				usize StringWords =
					ALIGN_UP(StringLength, sizeof(wl_uint)) / sizeof(wl_uint);
				TooLarge |= StringLength >= MAX_REQUEST_SIZE;
				TooLarge |= StringWords + WC > MAX_REQUEST_WORDS;
				WC		 += StringWords;
				break;

			case 'a':
				wl_array Array = VA_Next(Args, wl_array);
				WC++;

				if (!Array.Data && Array.Size)
					RequestArgError(
						Request,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"array is null with a non-zero size of %u",
						Array.Size
					);

				usize ArrayWords =
					ALIGN_UP(Array.Size, sizeof(wl_uint)) / sizeof(wl_uint);
				TooLarge |= Array.Size >= MAX_REQUEST_SIZE;
				TooLarge |= ArrayWords + WC > MAX_REQUEST_WORDS;
				WC		 += ArrayWords;
				break;

			case 'n':
				const wl_interface *Ctor = Request->Method->Constructors[CI++];
				const wl_interface *Interface = Ctor;
				if (!Ctor) {
					Interface = VA_Next(Args, const wl_interface *);
					if (!Interface) {
						RequestArgError(
							Request,
							WL_CLIENT_ERROR_INVALID_ARGUMENT,
							"interface cannot be null"
						);
					} else {
						usize NameLength = Interface->Name.Length;
						if (Interface->Name.Text) NameLength++;
						WC++;

						usize NameWords	 = ALIGN_UP(NameLength, sizeof(wl_uint))
										 / sizeof(wl_uint);
						TooLarge		|= NameLength >= MAX_REQUEST_SIZE;
						TooLarge		|= NameWords + WC > MAX_REQUEST_WORDS;
						WC				+= NameWords;
					}
					Request->ArgIndex++;

					VA_Next(Args, wl_uint);
					WC++;
					Request->ArgIndex++;
				}

				wl_object **New = VA_Next(Args, wl_object **);
				if (!New)
					RequestArgError(
						Request,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"constructed object out-param cannot be null"
					);

				WC++;
				break;

			case 'o':
				const wl_object *WlObject = VA_Next(Args, const wl_object *);

				if (!Nullable && !WlObject)
					RequestArgError(
						Request,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"object cannot be null"
					);

				if (WlObject
					&& ObjectClient(ToObject(WlObject)) != Request->Client)
					RequestArgError(
						Request,
						WL_CLIENT_ERROR_CROSSED_DISPLAYS,
						"object cannot belong to another display"
					);

				WC++;
				break;

			case 'd':
				wl_object *Destroyed = VA_Next(Args, wl_object *);

				if (!Nullable && !Destroyed)
					RequestArgError(
						Request,
						WL_CLIENT_ERROR_INVALID_ARGUMENT,
						"destructed object cannot be null"
					);

				if (Destroyed
					&& ObjectClient(ToObject(Destroyed)) != Request->Client)
					RequestArgError(
						Request,
						WL_CLIENT_ERROR_CROSSED_DISPLAYS,
						"destructed object cannot belong to another display"
					);

				WC++;
				break;

			default: Assert(false);
		}

		TooLarge |= WC > MAX_REQUEST_WORDS;
		Request->ArgIndex++;
	}

	if (TooLarge)
		RequestError(
			Request,
			WL_CLIENT_ERROR_REQUEST_TOO_LARGE,
			"requests cannot be larger than %#x bytes",
			MAX_REQUEST_SIZE
		);

	return WC;
}

static void
HandleRequestV(const object *Object, u16 Opcode, va_list List)
{
	Assert(Object);
	Assert(Opcode < Object->Wl.Interface->RequestCount);

	client *Client = ObjectClient(Object);
	Platform_LockMutex(&Client->OutLock);

	request Request = {
		.Client	  = Client,
		.Object	  = Object,
		.Method	  = &Object->Wl.Interface->Requests[Opcode],
		.Timeout  = StartTimeout(50),
		.ArgIndex = 1,
	};

	va_list Args;
	VA_Copy(Args, List);
	usize WordCount = WriteFilesAndValidateV(&Request, Args);
	VA_End(Args);

	if (Request.FilesOverflowed) {
		Request.FilesOverflowed = false;
		Request.FileCountToSkip = Request.FileCount - 1;
		Request.FileCount		= 0;
	}

	WriteWord(&Request, Object->Wl.Id);
	WriteWord(&Request, (WordCount * sizeof(wl_uint)) << 16 | Opcode);

	VA_Copy(Args, List);
	string Format = Request.Method->Format;
	for (usize I = 1, CI = 0; I < Format.Length; I++) {
		char C		  = Format.Text[I];
		bool Nullable = I < Format.Length - 1 && Format.Text[I + 1] == '?';
		if (Nullable) I++;

		switch (C) {
			case 'i': WriteWord(&Request, VA_Next(Args, wl_int)); break;

			case 'u': WriteWord(&Request, VA_Next(Args, wl_uint)); break;

			case 'r':
				wl_fixed Fixed = VA_Next(Args, wl_fixed);
				WriteWord(&Request, (u32) Fixed.Whole << 8 | Fixed.Fraction);
				break;

			case 'f': WriteFile(&Request, VA_Next(Args, wl_file), false); break;

			case 's':
				string String = VA_Next(Args, string);

				if (!String.Text) {
					WriteWord(&Request, 0);
					break;
				}

				if (String.Encoding == STRING_ENCODING_ASCII
					|| String.Encoding == STRING_ENCODING_UTF8)
				{
					WriteWord(&Request, String.Length + 1);
					WriteWords(&Request, String.Length, String.Text);
					if (String.Length % sizeof(wl_uint) == 0)
						WriteWord(&Request, 0);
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
				WriteWord(&Request, Array.Size);
				WriteWords(&Request, Array.Size, Array.Data);
				break;

			case 'n':
				const wl_interface *Ctor = Request.Method->Constructors[CI++];
				const wl_interface *Interface = Ctor;

				u32 Version = 0;
				if (!Ctor) {
					Interface = VA_Next(Args, const wl_interface *);
					Version	  = VA_Next(Args, wl_uint);
				}

				wl_object **New = VA_Next(Args, wl_object **);
				if (!New) break;
				if (!Interface) {
					*New = nullptr;
					break;
				}

				object *NewObject =
					CreateChildObject(Object, Interface, Version, 0);
				if (!NewObject) {
					*New = nullptr;
					break;
				}

				*New = &NewObject->Wl;
				if (!Ctor) {
					string Name = Interface->Name;
					WriteWord(&Request, Name.Length + 1);
					WriteWords(&Request, Name.Length, Name.Text);
					if (Name.Length % 4 == 0) WriteWord(&Request, 0);
					WriteWord(&Request, (*New)->Version);
				}
				WriteWord(&Request, (*New)->Id);
				break;

			case 'o':
				const wl_object *WlObject = VA_Next(Args, const wl_object *);
				WriteWord(&Request, WlObject ? WlObject->Id : 0);
				break;

			case 'd':
				wl_object *Destroyed = VA_Next(Args, wl_object *);
				WriteWord(&Request, Destroyed ? Destroyed->Id : 0);
				if (Destroyed && ObjectClient(ToObject(Destroyed)) == Client)
					DestroyObject(ToObjectMut(Destroyed), true);
				break;

			default: Assert(false);
		}
	}
	VA_End(Args);

	Platform_UnlockMutex(&Client->OutLock);

	VA_Copy(Args, List);
	DebugRequest(Client, WL_DEBUG_REQUEST_QUEUED, &Request, Args);
	VA_End(Args);

	VA_Copy(Args, List);
	for (usize I = 1, CI = 0; I < Format.Length; I++) {
		char C		  = Format.Text[I];
		bool Nullable = I < Format.Length - 1 && Format.Text[I + 1] == '?';
		if (Nullable) I++;

		switch (C) {
			case 'i': VA_Next(Args, wl_int); break;
			case 'u': VA_Next(Args, wl_uint); break;
			case 'r': VA_Next(Args, wl_fixed); break;
			case 'f': VA_Next(Args, wl_file); break;
			case 's': VA_Next(Args, string); break;
			case 'a': VA_Next(Args, wl_array); break;
			case 'n':
				const wl_interface *Interface =
					Request.Method->Constructors[CI++];
				if (!Interface) {
					VA_Next(Args, const wl_interface *);
					VA_Next(Args, wl_uint);
				}
				VA_Next(Args, wl_object **);
				break;
			case 'o': VA_Next(Args, const wl_object *); break;
			case 'd':
				wl_object *Destroyed = VA_Next(Args, wl_object *);
				if (Destroyed && ObjectClient(ToObject(Destroyed)) == Client)
					DestroyObject(ToObjectMut(Destroyed), true);
				break;
			default: Assert(false);
		}
	}
	VA_End(Args);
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
