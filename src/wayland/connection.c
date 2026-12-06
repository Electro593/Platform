/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "connection.h"

#include <platform/linux/linux.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/string.h>
#include <wayland.h>
#include <wayland/core.h>
#include <wayland/event.h>
#include <wayland/object.h>

#define OUT_WORD_CAPACITY 1024
#define OUT_FILE_CAPACITY (SYS_SCM_MAX_FD * sizeof(wl_file))

#define SEND_TIMEOUT		  5
#define MAX_BLOCKED_POLL_TIME 50

#define CONNECT_TIMEOUT			 50
#define MAX_BLOCKED_CONNECT_TIME 500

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

static bool
PollSocketForWrite(sys_fd Socket, usize Timeout, usize MaxTimeout)
{
	if (Socket < 0) return false;

	usize TotalTimeout = 0;
	while (TotalTimeout < MaxTimeout) {
		sys_pollfd Poll = {
			.FileDescriptor	 = Socket,
			.RequestedEvents = SYS_POLLOUT
		};
		s32 Result	  = Sys_Poll(&Poll, 1, Timeout);
		TotalTimeout += MaxTimeout;

		if (Result == -SYS_EINTR || Result == -SYS_EAGAIN) continue;
		if (Result < 0) return false;

		if (Poll.ReturnedEvents & (SYS_POLLHUP | SYS_POLLERR | SYS_POLLNVAL))
			return false;
		if (Poll.ReturnedEvents & SYS_POLLOUT) return true;
	}

	return false;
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
	if (Result == -SYS_EAGAIN && PollSocketForWrite(Socket, 50, 500))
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

	Platform_CreateMutex(&Connection->IdLock);
	InitObjectIds(Connection);
	Connection->EventQueue = CreateEventQueue(Connection);
	object *DisplayObject  = CreateObject(
		Connection,
		MIN_CLIENT_OBJECT_ID,
		0,
		WlDisplayInterface,
		Connection->EventQueue
	);
	Connection->Display = (wl_display *) &DisplayObject->Wl;

	Platform_CreateMutex(&Connection->OutLock);
	Connection->OutDataSize = 0;
	sys_cmsghdr *Files		= (sys_cmsghdr *) Connection->OutFilesData;
	Files->Length			= sizeof(sys_cmsghdr);
	Files->Level			= SYS_SOL_SOCKET;
	Files->Type				= SYS_SCM_RIGHTS;

	Platform_CreateMutex(&Connection->RequestLock);
	Connection->BuildingRequest	   = false;
	Connection->DirectRequest	   = false;
	Connection->RequestTooLarge	   = false;
	Connection->RequestDataCursor  = 0;
	Connection->RequestFilesCursor = 0;
	Connection->DirectRequestData  = nullptr;

	return Connection;
}

bool
IsConnected(const connection *Connection)
{
	Assert(Connection);
	return IsSocketConnected(AtomicLoad(&Connection->Socket));
}

/// \pre Must hold \ref connection.OutLock.
static void
DestroyOutData(connection *Connection)
{
	Connection->OutDataSize = 0;

	sys_cmsghdr *Files = (sys_cmsghdr *) Connection->OutFilesData;
	sys_fd		*Fds   = (sys_fd *) Files->Data;

	usize FilesSize = Files->Length - sizeof(sys_cmsghdr);
	Files->Length	= sizeof(sys_cmsghdr);
	Assert(FilesSize % sizeof(sys_fd) == 0);
	for (usize I = 0; I < FilesSize / sizeof(sys_fd); I++) Sys_Close(Fds[I]);
}

/// \pre Must hold \ref connection.OutLock.
static void
DestroyRequest(connection *Connection)
{
	Assert(Connection);
	if (!Connection->BuildingRequest) return;

	Connection->BuildingRequest	  = false;
	Connection->RequestDataCursor = 0;

	if (Connection->DirectRequest) {
		Connection->DirectRequest = false;
		Heap_FreeA(Connection->DirectRequestData);
		Connection->DirectRequestData = nullptr;
	}

	if (Connection->RequestFilesCursor) {
		sys_cmsghdr *Files = (sys_cmsghdr *) Connection->OutFilesData;

		usize FilesSize = Connection->RequestFilesCursor - Files->Length;
		Assert(FilesSize % sizeof(sys_fd) == 0);

		sys_fd *Fds = (sys_fd *) Files->Data;
		for (usize I = 0; I < FilesSize / sizeof(sys_fd); I++)
			Sys_Close(Fds[I]);

		Connection->RequestFilesCursor = 0;
	}
}

static bool
Disconnect(connection *Connection)
{
	Assert(Connection);
	sys_fd Socket = AtomicExchange(&Connection->Socket, -SYS_ENOENT);
	if (Socket < 0) return false;
	Sys_Close(Socket);
	return true;
}

void
DestroyConnection(connection *Connection)
{
	Disconnect(Connection);

	Platform_DestroyMutex(&Connection->OutLock);
	Platform_DestroyMutex(&Connection->IdLock);

	DestroyRequest(Connection);
	DestroyOutData(Connection);

	// TODO: Heap size helper
	Platform_FreeMemory(Connection, Connection->HeapSize);
}

static void
DisconnectionError(connection *Connection)
{
	Assert(Connection);
	if (Disconnect(Connection))
		ConnectionError(
			Connection,
			" unexpectedly lost connection to the wayland server"
		);
}

static bool
Send(connection *Connection, void *Data)
{
	Assert(Connection);
	Assert(Connection->OutDataSize);
	Assert(Data);

	sys_cmsghdr *Files	 = (sys_cmsghdr *) Connection->OutFilesData;
	sys_msghdr	 Message = {
		.IOVectors	   = &(sys_iovec){Data, Connection->OutDataSize},
		.IOVectorCount = 1
	};

	usize FilesSize = Files->Length > sizeof(sys_cmsghdr);
	if (FilesSize) {
		Message.Control		= Files;
		Message.ControlSize = ALIGN_UP(Files->Length, sizeof(Files->Data[0]));
	};

	while (true) {
		sys_fd Socket = AtomicLoad(&Connection->Socket);
		ssize  Result = Sys_SendMsg(Socket, &Message, SYS_MSG_NOSIGNAL);

		switch (Result) {
			case -SYS_EINTR: break;

			case -SYS_EAGAIN:
				if (Data != Message.IOVectors[0].Base)
					Mem_Cpy(
						Data,
						Message.IOVectors[0].Base,
						Message.IOVectors[0].Length
					);
				return false;

			case -SYS_EIO		:
			case -SYS_EBADF		:
			case -SYS_EPIPE		:
			case -SYS_ECONNRESET: DisconnectionError(Connection); return false;

			default:
				if (Result <= 0) {
					Assert(false);
					DisconnectionError(Connection);
					return false;
				}

				if (FilesSize) {
					Assert(FilesSize % sizeof(sys_fd) == 0);
					sys_fd *Fds = (sys_fd *) Files->Data;
					for (usize I = 0; I < FilesSize / sizeof(sys_fd); I++)
						Sys_Close(Fds[I]);

					Files->Length		= sizeof(sys_cmsghdr);
					Message.Control		= nullptr;
					Message.ControlSize = 0;
				}

				Assert(Result <= Message.IOVectors[0].Length);
				Connection->OutDataSize -= Result;
				if (Result == Message.IOVectors[0].Length) return true;

				Message.IOVectors[0].Base =
					(u08 *) Message.IOVectors[0].Base + Result;
				Message.IOVectors[0].Length -= Result;
		}
	}
}

static bool
FlushInternal(connection *Connection, void *Data)
{
	Assert(Connection);

	usize Timeout = 0;
	bool  CanSend = true;

	while (Timeout < MAX_BLOCKED_POLL_TIME) {
		if (CanSend) {
			if (Send(Connection, Data)) return true;
			CanSend = false;
		}

		sys_pollfd Poll = {
			.FileDescriptor	 = AtomicLoad(&Connection->Socket),
			.RequestedEvents = SYS_POLLOUT
		};
		s32 Result	= Sys_Poll(&Poll, 1, SEND_TIMEOUT);
		Timeout	   += SEND_TIMEOUT;
		if (Result == -SYS_EINTR || Result == -SYS_EAGAIN) continue;
		Assert(Result >= 0);

		if (Poll.ReturnedEvents & (SYS_POLLHUP | SYS_POLLERR | SYS_POLLNVAL)) {
			DisconnectionError(Connection);
			return false;
		}

		if (Poll.ReturnedEvents & SYS_POLLOUT) {
			Timeout = 0;
			CanSend = true;
		}
	}

	ConnectionError(Connection, "request buffer could not be flushed");
	return false;
}

void
BeginRequest(connection *Connection)
{
	Assert(Connection);
	Assert(!Connection->RequestFilesCursor);
	if (!IsConnected(Connection)) return;

	Platform_LockMutex(&Connection->RequestLock);

	Platform_LockMutex(&Connection->OutLock);
	sys_cmsghdr *Files			   = (sys_cmsghdr *) Connection->OutFilesData;
	Connection->BuildingRequest	   = true;
	Connection->RequestTooLarge	   = false;
	Connection->RequestDataCursor  = Connection->OutDataSize;
	Connection->RequestFilesCursor = Files->Length;
	Platform_UnlockMutex(&Connection->OutLock);
}

static bool
MaybeCompact(connection *Connection, usize WithSize)
{
	Assert(Connection);
	Assert(Connection->RequestDataCursor + WithSize <= MAX_DIRECT_MESSAGE_SIZE);

	if (Connection->DirectRequest) return true;
	if (Connection->RequestDataCursor + WithSize <= OUT_FILE_CAPACITY)
		return true;

	Platform_LockMutex(&Connection->OutLock);

	if (Connection->OutDataSize) {
		sys_cmsghdr *Files	   = (sys_cmsghdr *) Connection->OutFilesData;
		u16			 FilesSize = Files->Length;
		u16			 DataSize  = Connection->OutDataSize;

		Platform_UnlockMutex(&Connection->OutLock);
		if (!FlushInternal(Connection, Connection->OutData)) return false;
		Platform_LockMutex(&Connection->OutLock);

		if (FilesSize != Files->Length) {
			Mem_Cpy(
				Connection->OutFilesData + Files->Length,
				Connection->OutFilesData + FilesSize,
				Connection->RequestFilesCursor - FilesSize
			);
			Connection->RequestFilesCursor -= FilesSize - Files->Length;
		}

		Mem_Cpy(
			Connection->OutData + Connection->OutDataSize,
			Connection->OutData + DataSize,
			Connection->RequestDataCursor - DataSize
		);
		Connection->RequestDataCursor -= DataSize - Connection->OutDataSize;

		if (Connection->RequestDataCursor + WithSize <= OUT_FILE_CAPACITY) {
			Platform_UnlockMutex(&Connection->OutLock);
			return true;
		}
	}

	Connection->DirectRequest = true;
	Connection->DirectRequestData =
		Heap_AllocateA(Connection->Heap, MAX_DIRECT_MESSAGE_SIZE);
	Mem_Cpy(
		Connection->DirectRequestData,
		Connection->OutData,
		Connection->RequestDataCursor
	);
	Platform_UnlockMutex(&Connection->OutLock);
	return true;
}

bool
WriteWord(connection *Connection, wl_uint Word)
{ return WriteWords(Connection, sizeof(Word), &Word); }

bool
WriteWords(connection *Connection, usize Size, void *Data)
{
	Assert(Connection);
	Assert(!Size || Data);
	if (!Connection->BuildingRequest) return true;
	if (!Size) return true;

	usize AlignedSize = ALIGN_UP(Size, sizeof(wl_uint));
	if (Connection->RequestDataCursor > MAX_DIRECT_MESSAGE_SIZE - AlignedSize) {
		Connection->RequestTooLarge = true;
		Disconnect(Connection);
		return false;
	}
	if (!MaybeCompact(Connection, AlignedSize)) {
		DestroyRequest(Connection);
		return false;
	}

	Mem_Cpy(Connection->OutData + Connection->RequestDataCursor, Data, Size);
	Mem_Set(
		Connection->OutData + Connection->RequestDataCursor + Size,
		0,
		AlignedSize - Size
	);
	Connection->RequestDataCursor += AlignedSize;
	return true;
}

bool
WriteFile(connection *Connection, wl_file File)
{
	Assert(Connection);
	Assert(Connection->RequestFilesCursor <= MAX_OUT_FILES_SIZE - sizeof(File));

	sys_fd Result = Sys_Fcntl(File, SYS_F_DUPFD_CLOEXEC, 0);
	if (Result < 0) {
		Disconnect(Connection);
		DestroyRequest(Connection);
		return false;
	}

	if (!Connection->BuildingRequest) {
		Sys_Close(Result);
		return true;
	}

	Mem_Cpy(
		Connection->OutFilesData + Connection->RequestFilesCursor,
		&Result,
		sizeof(Result)
	);
	Connection->RequestFilesCursor += sizeof(Result);
	return true;
}

bool
EndRequest(connection *Connection)
{
	Assert(Connection);

	if (Connection->BuildingRequest) {
		Platform_LockMutex(&Connection->OutLock);

		wl_uint *Word2 =
			(wl_uint *) (Connection->OutData + Connection->OutDataSize) + 1;
		usize RequestSize =
			Connection->RequestDataCursor - Connection->OutDataSize;
		*Word2 |= RequestSize << 16;

		Connection->OutDataSize = Connection->RequestDataCursor;
		sys_cmsghdr *Files		= (sys_cmsghdr *) Connection->OutFilesData;
		Files->Length			= Connection->RequestFilesCursor;

		Platform_UnlockMutex(&Connection->OutLock);

		if (Connection->DirectRequest
			&& !FlushInternal(Connection, Connection->DirectRequestData))
			DestroyRequest(Connection);
	}

	bool Success = Connection->BuildingRequest;
	if (Success) DestroyRequest(Connection);
	Platform_UnlockMutex(&Connection->RequestLock);
	return Success;
}
