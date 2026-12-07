/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "connection.h"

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
		sys_errno  Result = Sys_Poll(&Poll, 1, 0);
		if (Result == -SYS_EINTR || Result == -SYS_EAGAIN) continue;
		Assert(Result >= 0);
		return !(
			Poll.ReturnedEvents & (SYS_POLLHUP | SYS_POLLERR | SYS_POLLNVAL)
		);
	}
}

static sys_errno
PollSocketForWrite(sys_fd Socket, usize Timeout, usize MaxTimeout)
{
	if (Socket < 0) return 0;

	usize TotalTimeout = 0;
	while (TotalTimeout < MaxTimeout) {
		sys_pollfd Poll = {
			.FileDescriptor	 = Socket,
			.RequestedEvents = SYS_POLLOUT
		};
		sys_errno Result  = Sys_Poll(&Poll, 1, Timeout);
		TotalTimeout	 += MaxTimeout;

		if (Result == -SYS_EINTR || Result == -SYS_EAGAIN) continue;
		if (Result < 0) return Result;

		if (Poll.ReturnedEvents & (SYS_POLLHUP | SYS_POLLERR | SYS_POLLNVAL))
			return -SYS_ECONNRESET;
		if (Poll.ReturnedEvents & SYS_POLLOUT) return 0;
	}

	return -SYS_ETIMEDOUT;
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

	sys_errno Result =
		Sys_Connect(Socket, (sys_sockaddr *) &Address, sizeof(Address));
	if (Result == 0) return Socket;
	if (Result == -SYS_EAGAIN && !PollSocketForWrite(Socket, 50, 500))
		return true;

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

static sys_fd
WriteToSocket(sys_fd Socket, void *Data, u16 *DataSize, sys_cmsghdr *Files)
{
	Assert(Data);
	Assert(DataSize);
	Assert(*DataSize);
	Assert(Files);
	Assert(Files->Length >= sizeof(sys_cmsghdr));

	Assert(*DataSize % sizeof(wl_uint) == 0);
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

	while (true) {
		ssize Result =
			Sys_SendMsg(Socket, &Message, SYS_MSG_DONTWAIT | SYS_MSG_NOSIGNAL);

		switch (Result) {
			case -SYS_EINTR		: break;

			case -SYS_EAGAIN	: return -SYS_EAGAIN;

			case -SYS_EIO		:
			case -SYS_EBADF		:
			case -SYS_EPIPE		:
			case -SYS_ECONNRESET: return -SYS_ECONNRESET;

			default:
				if (Result <= 0) {
					Assert(false);
					return -SYS_ECONNRESET;
				}

				if (FilesSize) {
					CloseFiles(Files);
					FilesSize			= 0;
					Message.Control		= nullptr;
					Message.ControlSize = 0;
				}

				if (Result == Message.IOVectors[0].Length) {
					*DataSize = 0;
					return true;
				}

				Assert(Result < Message.IOVectors[0].Length);
				Message.IOVectors[0].Length -= Result;
				Message.IOVectors[0].Base =
					(u08 *) Message.IOVectors[0].Base + Result;
				*DataSize = Message.IOVectors[0].Length;
		}
	}
}

bool
IsConnected(const connection *Connection)
{
	Assert(Connection);
	return IsSocketConnected(AtomicLoad(&Connection->Socket));
}

bool
Disconnect(connection *Connection)
{
	Assert(Connection);
	sys_fd Socket = AtomicExchange(&Connection->Socket, -SYS_ENOENT);
	if (Socket < 0) return false;
	Sys_Close(Socket);
	return true;
}

static void
ConnectionErrorV(
	connection	 *Connection,
	const object *Object,
	u32			  Code,
	bool		  IsError,
	char		 *Format,
	va_list		  Args
)
{
	Assert(Connection);
	Assert(Format);

	if (IsError) Disconnect(Connection);

	wl_display *Display = ConnectionDisplay(Connection);
	if (!Display->Events->Error) return;

	Display->Events->Error(
		Display,
		Object ? &Object->Wl : (const wl_object *) Display,
		Code,
		FVString(CString(Format), Args)
	);
}

void
ConnectionError(connection *Connection, wl_client_error Code, char *Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);
	ConnectionErrorV(Connection, nullptr, Code, false, Format, Args);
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
		false,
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
	va_list Args;
	VA_Start(Args, Format);
	// TODO: Arg name + type string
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
}

connection *
CreateConnection(void)
{
	sys_fd Socket = ConnectToSocket();
	if (Socket < 0) return nullptr;

	usize HeapSize = 16 * 1024 * 1024;
	void *Data	   = Platform_AllocateMemory(HeapSize);
	if (!Data) return nullptr;

	// TODO: Auto-sizing heap
	heap	   *Heap	   = Heap_Init(Data, HeapSize);
	connection *Connection = Heap_AllocateA(Heap, sizeof(connection));
	Connection->HeapSize   = HeapSize;
	Connection->Heap	   = Heap;

	AtomicStore(&Connection->Socket, Socket);

	Connection->Queue = CreateQueue(Connection);

	Platform_CreateMutex(&Connection->IdLock);
	Connection->Display = InitObjects(Connection);

	Platform_CreateMutex(&Connection->OutLock);
	Platform_CreateMutex(&Connection->RequestLock);
	Connection->OutDataSize = 0;
	sys_cmsghdr *Files		= (sys_cmsghdr *) Connection->OutFilesData;
	Files->Length			= sizeof(sys_cmsghdr);
	Files->Level			= SYS_SOL_SOCKET;
	Files->Type				= SYS_SCM_RIGHTS;

	return Connection;
}

void
DestroyConnection(connection *Connection)
{
	Disconnect(Connection);
	CloseFiles((sys_cmsghdr *) Connection->OutFilesData);

	Platform_DestroyMutex(&Connection->RequestLock);
	Platform_DestroyMutex(&Connection->OutLock);
	Platform_DestroyMutex(&Connection->IdLock);

	// TODO: Heap size helper
	Platform_FreeMemory(Connection, Connection->HeapSize);
}

bool
FlushInternal(connection *Connection, void *Data)
{
	Assert(Connection);
	while (true) {
		sys_errno Result = WriteToSocket(
			AtomicLoad(&Connection->Socket),
			Data,
			&Connection->OutDataSize,
			(sys_cmsghdr *) Connection->OutFilesData
		);
		if (Result == 0) return true;

		if (Result == -SYS_EAGAIN)
			Result = PollSocketForWrite(AtomicLoad(&Connection->Socket), 5, 50);

		if (Result == -SYS_ETIMEDOUT) {
			ConnectionError(
				Connection,
				WL_CLIENT_ERROR_STALLED_OUT,
				"request buffer could not be flushed"
			);
			return false;
		}

		if (Result == -SYS_ECONNRESET) {
			if (Disconnect(Connection))
				ConnectionError(
					Connection,
					WL_CLIENT_ERROR_DISCONNECTED,
					"lost connection to the wayland server"
				);
			return false;
		}

		Assert(Result == 0);
	}
}
