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
#include <util/scalar.h>
#include <wayland.h>

#define OUT_WORD_CAPACITY (U16_MAX / sizeof(wl_uint))
#define OUT_FILE_CAPACITY SYS_SCM_MAX_FD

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
static void
Send(
	connection	*Connection,
	usize		 WordCount,
	usize		 FileCount,
	wl_uint		*Words,
	sys_cmsghdr *Files
)
{
	Assert(Connection);
	Assert(WordCount);
	Assert(Words);
	Assert(!FileCount || Files);

	if (FileCount)
		Files->Length = sizeof(sys_cmsghdr) + FileCount * sizeof(wl_file);

	u16		   Size	   = WordCount * sizeof(wl_uint);
	sys_msghdr Message = {
		.IOVectors	   = &(sys_iovec){Words, Size},
		.IOVectorCount = 1,
		.Control	   = FileCount ? Files : nullptr,
		.ControlSize =
			FileCount ? ALIGN_UP(Files->Length, sizeof(Files->Data[0])) : 0
	};

	while (true) {
		ssize Result = Sys_SendMsg(
			AtomicLoad(&Connection->Socket),
			&Message,
			SYS_MSG_NOSIGNAL
		);

		switch (Result) {
			case -SYS_EINTR		:
			case -SYS_EAGAIN	: break;

			case -SYS_EIO		:
			case -SYS_EBADF		:
			case -SYS_EPIPE		:
			case -SYS_ECONNRESET: Disconnect(Connection); return;

			default:
				if (Result == Message.IOVectors[0].Length) return;
				if (Result <= 0) {
					Assert(false);
					Disconnect(Connection);
					return;
				}

				Assert(Result <= Message.IOVectors[0].Length);
				Message.IOVectors[0].Base =
					(u08 *) Message.IOVectors[0].Base + Result;
				Message.IOVectors[0].Length -= Result;
				Message.Control				 = nullptr;
				Message.ControlSize			 = 0;
		}
	}
}

/// \pre Must hold \ref connection.OutLock.
static void
FlushInternal(connection *Connection)
{
	Assert(Connection);

	Send(
		Connection,
		Connection->OutWordCount,
		Connection->OutFileCount,
		Connection->OutWords,
		Connection->OutFiles
	);

	wl_file *Files = (wl_file *) Connection->OutFiles->Data;
	for (usize I = 0; I < Connection->OutFileCount; I++) Sys_Close(Files[I]);

	Connection->OutWordCount = 0;
	Connection->OutFileCount = 0;
}

bool
BeginMessage(
	connection *Connection,
	usize		WordCount,
	usize		FileCount,
	message	   *MessageOut
)
{
	Assert(Connection);
	Assert(WordCount >= 2);
	Assert(WordCount <= OUT_WORD_CAPACITY);
	Assert(FileCount <= OUT_FILE_CAPACITY);
	Assert(MessageOut);

	Platform_LockMutex(&Connection->OutLock);

	if (!IsConnected(Connection)) {
		Platform_UnlockMutex(&Connection->OutLock);
		return false;
	}

	message Message = {
		.Connection = Connection,
		.WordCount	= WordCount,
		.FileCount	= FileCount,
	};

	if (WordCount > OUT_WORD_CAPACITY - Connection->OutWordCount
		|| FileCount > OUT_FILE_CAPACITY - Connection->OutFileCount)
	{
		if (Connection->OutWordCount) FlushInternal(Connection);
		if (!IsConnected(Connection)) {
			Platform_UnlockMutex(&Connection->OutLock);
			return false;
		}
	}

	Message.Words = Connection->OutWords + Connection->OutWordCount;
	Message.Files =
		(wl_file *) Connection->OutFiles->Data + Connection->OutFileCount;

	*MessageOut = Message;
	return true;
}

void
WriteWord(message *Message, wl_uint Word)
{
	Assert(Message);
	Assert(Message->WordIndex < Message->WordCount);
	Message->Words[Message->WordIndex++] = Word;
}

void
WriteWords(message *Message, usize Size, void *Data)
{
	Assert(Message);
	Assert(!Size || Data);
	if (!Size) return;

	u16 Count = (Size + sizeof(wl_uint) - 1) / sizeof(wl_uint);
	Assert(Message->WordIndex + Count <= Message->WordCount);

	Message->Words[Message->WordIndex + Count - 1] = 0;
	Mem_Cpy(Message->Words + Message->WordIndex, Data, Size);
	Message->WordIndex += Count;
}

void
WriteFile(message *Message, wl_file File)
{
	Assert(Message);
	Assert(Message->FileIndex < Message->FileCount);

	while (true) {
		s32 Result = Sys_Fcntl(File, SYS_F_DUPFD_CLOEXEC, 0);
		if (Result != -SYS_EAGAIN) {
			Assert(Result >= 0);
			Message->Files[Message->FileIndex++] = Result;
			return;
		}
	}
}

void
AbortMessage(message *Message)
{
	Assert(Message);
	Platform_UnlockMutex(&Message->Connection->OutLock);
	Mem_Set(Message, 0, sizeof(message));
}

void
CommitMessage(message *Message)
{
	Assert(Message);
	Message->Connection->OutWordCount += Message->WordCount;
	Message->Connection->OutFileCount += Message->FileCount;
	Platform_UnlockMutex(&Message->Connection->OutLock);
	Mem_Set(Message, 0, sizeof(message));
}
