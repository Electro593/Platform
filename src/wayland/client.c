/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "client.h"

#include "event.h"
#include "object.h"

#include <platform/linux/linux.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/string.h>
#include <wayland.h>
#include <wayland/core.h>

#define OUT_WORD_CAPACITY 1024
#define OUT_FILE_CAPACITY (SYS_SCM_MAX_FD * sizeof(wl_file))

static bool
IsSocketConnected(sys_fd Socket)
{
	if (Socket < 0) return false;

	while (true) {
		sys_pollfd Poll	  = {.FileDescriptor = Socket};
		s32		   Result = Sys_Poll(&Poll, 1, 0);
		if (Result == -SYS_EINTR || Result == -SYS_EAGAIN) continue;
		Assert(Result >= 0);
		return !(
			Poll.ReturnedEvents & (SYS_POLLHUP | SYS_POLLERR | SYS_POLLNVAL)
		);
	}
}

static s32
PollSocketForWrite(sys_fd Socket, s32 Timeout)
{
	if (Socket < 0) return 0;

	while (true) {
		sys_pollfd Poll = {
			.FileDescriptor	 = Socket,
			.RequestedEvents = SYS_POLLOUT
		};
		s32 Result = Sys_Poll(&Poll, 1, Timeout);
		if (Result == -SYS_EINTR || Result == -SYS_EAGAIN) continue;

		if (Result < 0) return Result;

		if (Poll.ReturnedEvents & (SYS_POLLHUP | SYS_POLLERR | SYS_POLLNVAL))
			return -SYS_ECONNRESET;

		if (Poll.ReturnedEvents & SYS_POLLOUT) return 0;
		return -SYS_ETIMEDOUT;
	}
}

internal sys_fd
ConnectToSocketByName(string Name)
{
	sys_sockaddr_unix Address;
	if (Name.Length >= sizeof(Address.Data)) return -SYS_EINVAL;

	sys_fd Socket = Sys_Socket(
		SYS_ADDRESS_FAMILY_UNIX,
		SYS_SOCK_STREAM | SYS_SOCK_NONBLOCK,
		0
	);
	if (Socket < 0) return Socket;

	Address.Family = SYS_ADDRESS_FAMILY_UNIX;
	Mem_Cpy(Address.Data, Name.Text, Name.Length);
	Address.Data[Name.Length] = 0;

	s32 Result =
		Sys_Connect(Socket, (sys_sockaddr *) &Address, sizeof(Address));
	if (Result == 0) return Socket;
	if (Result == -SYS_EAGAIN && !PollSocketForWrite(Socket, 100))
		return Socket;

	Sys_Close(Socket);
	return -SYS_EINVAL;
}

static sys_fd
ConnectToSocket(void)
{
	sys_fd Socket;
	string WaylandSocket = Platform_GetEnvParam(CStringL("WAYLAND_SOCKET"));

	if (WaylandSocket.Length) {
		// TODO: Clear this from env
		// Platform_ClearEnvParam(CStringL("WAYLAND_SOCKET"));
	}

	if (String_TryParseS32(WaylandSocket, &Socket) && IsSocketConnected(Socket))
		return Socket;

	string XdgRuntimeDir = Platform_GetEnvParam(CStringL("XDG_RUNTIME_DIR"));
	if (!XdgRuntimeDir.Length) return -SYS_ENOENT;

	string WaylandDisplay = Platform_GetEnvParam(CStringL("WAYLAND_DISPLAY"));
	if (WaylandDisplay.Length) {
		Socket = ConnectToSocketByName(
			FStringL("%s/%s", XdgRuntimeDir, WaylandDisplay)
		);
		if (Socket >= 0) return Socket;
	}

	Socket = ConnectToSocketByName(FStringL("%s/wayland-0", XdgRuntimeDir));
	if (Socket >= 0) return Socket;

	return -SYS_ENOENT;
}

static void
CloseFiles(sys_cmsghdr *Files)
{
	Assert(Files);
	sys_fd *Fds	  = (sys_fd *) Files->Data;
	usize	Size  = Files->Length - sizeof(sys_cmsghdr);
	Files->Length = sizeof(sys_cmsghdr);

	Assert(Size % sizeof(sys_fd) == 0);
	for (usize I = 0; I < Size / sizeof(sys_fd); I++) Sys_Close(Fds[I]);
}

static s32
WriteToSocket(sys_fd Socket, void *Data, u16 *DataSize, sys_cmsghdr *Files)
{
	if (Socket < 0) return -SYS_EBADF;

	Assert(Data);
	Assert(DataSize);
	Assert(*DataSize);
	Assert(Files);
	Assert(Files->Length >= sizeof(sys_cmsghdr));

	sys_msghdr Message = {
		.IOVectors	   = &(sys_iovec){Data, *DataSize},
		.IOVectorCount = 1
	};

	usize FilesSize = Files->Length - sizeof(sys_cmsghdr);
	Assert(FilesSize % sizeof(sys_fd) == 0);
	if (FilesSize) {
		Message.Control		= Files;
		Message.ControlSize = ALIGN_UP(Files->Length, sizeof(Files->Data[0]));
	};

	if (!*DataSize) {
		Assert(!FilesSize);
		return 0;
	}

	s32 Errno = -SYS_ECONNRESET;

	while (true) {
		ssize Result =
			Sys_SendMsg(Socket, &Message, SYS_MSG_DONTWAIT | SYS_MSG_NOSIGNAL);

		switch (Result) {
			case -SYS_EINTR		: break;

			case -SYS_EAGAIN	: Errno = -SYS_EAGAIN; goto shift;

			case -SYS_EIO		:
			case -SYS_EBADF		:
			case -SYS_EPIPE		:
			case -SYS_ECONNRESET: goto shift;

			default:
				if (Result <= 0) {
					Assert(false);
					goto shift;
				}

				if (FilesSize) {
					CloseFiles(Files);
					FilesSize			= 0;
					Message.Control		= nullptr;
					Message.ControlSize = 0;
				}

				if (Result == Message.IOVectors[0].Length) {
					*DataSize = 0;
					return 0;
				}

				Assert(Result < Message.IOVectors[0].Length);
				Message.IOVectors[0].Length -= Result;
				Message.IOVectors[0].Base =
					(u08 *) Message.IOVectors[0].Base + Result;
		}
	}

shift:
	ssize BytesWritten = *DataSize - Message.IOVectors[0].Length;
	Mem_Cpy(Data, Data + BytesWritten, Message.IOVectors[0].Length);
	*DataSize = Message.IOVectors[0].Length;
	return Errno;
}

bool
IsConnected(const client *Client)
{
	Assert(Client);
	return IsSocketConnected(AtomicLoad(&Client->Socket));
}

bool
Disconnect(client *Client)
{
	Assert(Client);
	sys_fd Socket = AtomicExchange(&Client->Socket, -SYS_ENOENT);
	if (Socket < 0) return false;
	Sys_Close(Socket);
	return true;
}

static void
ConnectionErrorV(
	client		 *Client,
	const object *Object,
	u32			  Code,
	bool		  IsError,
	char		 *Format,
	va_list		  Args
)
{
	Assert(Client);
	Assert(Format);

	if (IsError) Disconnect(Client);
	wl_display *Display = ConnectionDisplay(Client);

	void (*Error)(wl_display *, const wl_object *, u32, string) =
		AtomicLoad(&Display->Events->Error);

	if (Error) {
		Stack_Push();
		Error(
			Display,
			Object ? &Object->Wl : (const wl_object *) Display,
			Code,
			FVString(CString(Format), Args)
		);
		Stack_Pop();
	}
}

void
ConnectionError(client *Client, wl_client_error Code, char *Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);
	ConnectionErrorV(Client, nullptr, Code, true, Format, Args);
	VA_End(Args);
}

void
ConnectionWarning(client *Client, wl_client_warning Code, char *Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);
	ConnectionErrorV(Client, nullptr, Code, false, Format, Args);
	VA_End(Args);
}

void
ObjectError(const object *Object, wl_client_error Code, char *Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);
	ConnectionErrorV(
		ObjectConnection(Object),
		Object,
		Code,
		true,
		Format,
		Args
	);
	VA_End(Args);
}

void
ObjectWarning(const object *Object, wl_client_warning Code, char *Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);
	ConnectionErrorV(
		ObjectConnection(Object),
		Object,
		Code,
		false,
		Format,
		Args
	);
	VA_End(Args);
}

void
RequestError(
	const object			  *Object,
	const wl_interface_method *Method,
	wl_client_error			   Code,
	char					  *Format,
	...
)
{
	Stack_Push();
	va_list Args;
	VA_Start(Args, Format);
	ConnectionErrorV(
		ObjectConnection(Object),
		Object,
		Code,
		true,
		FStringL("in %s: %s\0", Method->Name, CString(Format)).Text,
		Args
	);
	VA_End(Args);
	Stack_Pop();
}

void
RequestArgError(
	const object			  *Object,
	const wl_interface_method *Method,
	usize					   ArgIndex,
	wl_client_error			   Code,
	char					  *Format,
	...
)
{
	Stack_Push();
	va_list Args;
	VA_Start(Args, Format);
	ConnectionErrorV(
		ObjectConnection(Object),
		Object,
		Code,
		true,
		FStringL(
			"in %s, argument %zu: %s\0",
			Method->Name,
			ArgIndex + 1,
			CString(Format)
		)
			.Text,
		Args
	);
	VA_End(Args);
	Stack_Pop();
}

client *
CreateConnection(void)
{
	sys_fd Socket = ConnectToSocket();
	if (Socket < 0) return nullptr;

	usize HeapSize = 16 * 1024 * 1024;
	void *Data	   = Platform_AllocateMemory(HeapSize);
	if (!Data) return nullptr;

	// TODO: Auto-sizing heap
	heap   *Heap	 = Heap_Init(Data, HeapSize);
	client *Client	 = Heap_AllocateA(Heap, sizeof(client));
	Client->HeapSize = HeapSize;
	Client->Heap	 = Heap;

	AtomicStore(&Client->Socket, Socket);

	Client->Queue = CreateQueue(Client);

	Platform_CreateMutex(&Client->IdLock);
	Client->Display = InitObjects(Client);

	Platform_CreateMutex(&Client->InLock);
	Client->InWordCount = 0;
	Client->InFileCount = 0;
	Client->DirectIn	= nullptr;

	Platform_CreateMutex(&Client->OutLock);
	Client->OutDataSize		= 0;
	Client->OutFiles.Length = sizeof(sys_cmsghdr);
	Client->OutFiles.Level	= SYS_SOL_SOCKET;
	Client->OutFiles.Type	= SYS_SCM_RIGHTS;

	return Client;
}

void
DestroyConnection(client *Client)
{
	Disconnect(Client);
	CloseFiles(&Client->OutFiles);

	Platform_DestroyMutex(&Client->OutLock);
	Platform_DestroyMutex(&Client->InLock);
	Platform_DestroyMutex(&Client->IdLock);

	// TODO: Heap size helper
	Platform_FreeMemory(Client->Heap, Client->HeapSize);
}

static s32
DoFlush(client *Client, void *Data, s32 Timeout)
{
	Assert(Client);
	while (true) {
		s32 Result = WriteToSocket(
			AtomicLoad(&Client->Socket),
			Data,
			&Client->OutDataSize,
			&Client->OutFiles
		);
		if (Result == 0) return 0;

		if (Result == -SYS_EAGAIN)
			Result = PollSocketForWrite(AtomicLoad(&Client->Socket), Timeout);

		if (Result == -SYS_ETIMEDOUT) return -SYS_ETIMEDOUT;

		if (Result != 0) {
			if (Disconnect(Client))
				ConnectionError(
					Client,
					WL_CLIENT_ERROR_DISCONNECTED,
					"lost client to the wayland server"
				);
			return -SYS_ECONNRESET;
		}
	}
}

void
Flush(client *Client, s32 Timeout)
{
	Assert(Client);
	Platform_LockMutex(&Client->OutLock);
	s32 Result = 0;
	if (Client->OutDataSize) Result = DoFlush(Client, Client->OutData, Timeout);
	Platform_UnlockMutex(&Client->OutLock);

	if (Result == -SYS_ETIMEDOUT)
		ConnectionWarning(
			Client,
			WL_CLIENT_WARNING_WRITE_TIMEOUT,
			"request buffer was not fully flushed"
		);
}

bool
FlushInternal(client *Client, void *Data)
{
	Assert(Client);
	s32 Result = DoFlush(Client, Data, 50);

	if (Result == -SYS_ETIMEDOUT) {
		ConnectionError(
			Client,
			WL_CLIENT_ERROR_WRITE_TIMEOUT,
			"request buffer could not be flushed"
		);
		return false;
	}

	return Result == 0;
}
