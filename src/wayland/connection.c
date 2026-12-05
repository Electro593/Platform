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
#include <wayland.h>

#define OUT_WORD_CAPACITY 1024
#define OUT_FILE_CAPACITY (SYS_SCM_MAX_FD * sizeof(wl_file))

#define SEND_TIMEOUT		  5
#define MAX_BLOCKED_POLL_TIME 50

bool
IsConnected(const connection *Connection)
{
	Assert(Connection);

	sys_pollfd Poll	  = {.FileDescriptor = AtomicLoad(&Connection->Socket)};
	s32		   Result = Sys_Poll(&Poll, 1, 0);
	Assert(Result >= 0);

	return !(Poll.ReturnedEvents & (SYS_POLLHUP | SYS_POLLERR | SYS_POLLNVAL));
}

static void
Disconnect(connection *Connection)
{
	Assert(Connection);
	sys_fd Socket = AtomicExchange(&Connection->Socket, -SYS_ENOENT);
	if (Socket >= 0) Sys_Close(Socket);
}

static void
DisconnectionError(connection *Connection)
{
	Assert(Connection);
	sys_fd Socket = AtomicExchange(&Connection->Socket, -SYS_ENOENT);
	if (Socket < 0) return;
	ConnectionError(
		Connection,
		" unexpectedly lost connection to the wayland server"
	);
}

static sys_cmsghdr *
AllocateFiles(connection *Connection, u08 FileCount)
{
	Assert(Connection);
	Assert(FileCount);

	sys_cmsghdr *Files;
	usize		 FilesSize = sizeof(sys_cmsghdr) + FileCount * sizeof(wl_file);
	usize		 DataSize  = ALIGN_UP(FilesSize, sizeof(Files->Data[0]));

	Files  = Heap_AllocateA(Connection->Heap, DataSize);
	*Files = (sys_cmsghdr){FilesSize, SYS_SOL_SOCKET, SYS_SCM_RIGHTS};
	return Files;
}

/// \pre Must hold \ref connection.OutLock.
static bool
Send(connection *Connection, bool Direct)
{
	Assert(Connection);
	Assert(!Direct || Connection->DirectRequest);

	void *Data = Direct ? Connection->DirectRequestData : Connection->OutData;
	Assert(Data);

	sys_cmsghdr *Files	 = (sys_cmsghdr *) &Connection->OutFilesData;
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

/// \pre Must hold \ref connection.OutLock.
static bool
FlushInternal(connection *Connection, bool Direct)
{
	Assert(Connection);

	usize Timeout = 0;
	bool  CanSend = true;

	while (Timeout < MAX_BLOCKED_POLL_TIME) {
		if (CanSend) {
			if (Send(Connection, Direct)) return true;
			CanSend = false;
		}

		sys_pollfd Poll = {
			.FileDescriptor	 = AtomicLoad(&Connection->Socket),
			.RequestedEvents = SYS_POLLOUT
		};
		s32 Result	= Sys_Poll(&Poll, 1, SEND_TIMEOUT);
		Timeout	   += SEND_TIMEOUT;
		Assert(Result >= 0);

		if (!(Poll.ReturnedEvents & (SYS_POLLHUP | SYS_POLLERR | SYS_POLLNVAL)))
		{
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

static void
DestroyRequest(connection *Connection)
{
	Assert(Connection);
	if (Connection->DirectRequest) Heap_FreeA(Connection->DirectRequestData);
	Connection->RequestTooLarge = false;
	Connection->DirectRequest	= false;
	Connection->MessageDataSize = 0;

	if (Connection->MessageFilesSize) {
		sys_cmsghdr *Files = (sys_cmsghdr *) &Connection->OutFilesData;

		usize FilesSize = Connection->MessageFilesSize - Files->Length;
		Assert(FilesSize % sizeof(sys_fd) == 0);

		sys_fd *Fds = (sys_fd *) Files->Data;
		for (usize I = 0; I < FilesSize / sizeof(sys_fd); I++)
			Sys_Close(Fds[I]);

		Connection->MessageFilesSize = 0;
	}
}

bool
BeginRequest(connection *Connection)
{
	Assert(Connection);
	Assert(!Connection->MessageFilesSize);

	Platform_LockMutex(&Connection->OutLock);

	if (!IsConnected(Connection)) {
		Platform_UnlockMutex(&Connection->OutLock);
		return false;
	}

	Connection->RequestTooLarge	 = false;
	Connection->MessageFilesSize = sizeof(sys_cmsghdr);
	return true;
}

static bool
MaybeCompact(connection *Connection, usize WithSize)
{
	Assert(Connection);
	Assert(Connection->MessageDataSize + WithSize <= MAX_DIRECT_MESSAGE_SIZE);

	if (Connection->DirectRequest) return true;
	if (Connection->MessageDataSize + WithSize <= OUT_FILE_CAPACITY)
		return true;

	if (Connection->OutDataSize) {
		sys_cmsghdr *Files	   = (sys_cmsghdr *) &Connection->OutFilesData;
		u16			 FilesSize = Files->Length;
		u16			 DataSize  = Connection->OutDataSize;

		if (!FlushInternal(Connection, false)) return false;

		if (FilesSize != Files->Length) {
			Mem_Cpy(
				Connection->OutFilesData + Files->Length,
				Connection->OutFilesData + FilesSize,
				Connection->MessageFilesSize - FilesSize
			);
			Connection->MessageFilesSize -= FilesSize - Files->Length;
		}

		Mem_Cpy(
			Connection->OutData + Connection->OutDataSize,
			Connection->OutData + DataSize,
			Connection->MessageDataSize - DataSize
		);
		Connection->MessageDataSize -= DataSize - Connection->OutDataSize;

		if (Connection->MessageDataSize + WithSize <= OUT_FILE_CAPACITY)
			return true;
	}

	Connection->DirectRequest = true;
	Connection->DirectRequestData =
		Heap_AllocateA(Connection->Heap, MAX_DIRECT_MESSAGE_SIZE);
	Mem_Cpy(
		Connection->DirectRequestData,
		Connection->OutData,
		Connection->MessageDataSize
	);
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
	if (!IsConnected(Connection)) return true;
	if (!Size) return true;

	usize AlignedSize = ALIGN_UP(Size, sizeof(wl_uint));
	if (Connection->MessageDataSize > MAX_DIRECT_MESSAGE_SIZE - AlignedSize) {
		DestroyRequest(Connection);
		Disconnect(Connection);
		Connection->RequestTooLarge = true;
		return false;
	}
	if (!MaybeCompact(Connection, AlignedSize)) return false;

	Mem_Cpy(Connection->OutData + Connection->MessageDataSize, Data, Size);
	Mem_Set(
		Connection->OutData + Connection->MessageDataSize + Size,
		0,
		AlignedSize - Size
	);
	Connection->MessageDataSize += AlignedSize;
	return true;
}

bool
WriteFile(connection *Connection, wl_file File)
{
	Assert(Connection);

	sys_cmsghdr *Files = (sys_cmsghdr *) &Connection->OutFilesData;
	Assert(Files->Length <= MAX_OUT_FILES_SIZE - sizeof(File));

	sys_fd Result = Sys_Fcntl(File, SYS_F_DUPFD_CLOEXEC, 0);
	if (Result < 0) {
		DestroyRequest(Connection);
		Disconnect(Connection);
		return false;
	}

	if (!IsConnected(Connection)) {
		Sys_Close(Result);
		return true;
	}

	Mem_Cpy(
		Connection->OutFilesData + Connection->MessageFilesSize,
		&Result,
		sizeof(Result)
	);
	Connection->MessageFilesSize += sizeof(Result);
	return true;
}

bool
EndRequest(connection *Connection)
{
	Assert(Connection);

	if (IsConnected(Connection)) {
		wl_uint *Word2 =
			(wl_uint *) (Connection->OutData + Connection->OutDataSize) + 1;
		*Word2 |= (Connection->MessageDataSize - Connection->OutDataSize) << 16;

		if (Connection->DirectRequest) {
			FlushInternal(Connection, true);
		} else {
			Connection->OutDataSize = Connection->MessageDataSize;
			sys_cmsghdr *Files		= (sys_cmsghdr *) &Connection->OutFilesData;
			Files->Length			= Connection->MessageFilesSize;
		}
	}

	DestroyRequest(Connection);
	Platform_UnlockMutex(&Connection->OutLock);
	return IsConnected(Connection);
}
