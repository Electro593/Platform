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
#include <util/memory.h>
#include <wayland.h>

#define OUT_WORD_CAPACITY 8192
#define OUT_FILE_CAPACITY 256

bool
IsConnected(const connection *Connection)
{
	Assert(Connection);

	sys_pollfd Poll = {.FileDescriptor = Connection->Socket};
	s32 Result = Sys_Poll(&Poll, 1, 0);
	Assert(Result >= 0);

	return !(Poll.ReturnedEvents & (SYS_POLLHUP | SYS_POLLERR | SYS_POLLNVAL));
}

static sys_cmsghdr *
AllocateFiles(connection *Connection, usize FileCount)
{
	Assert(Connection);
	if (!FileCount) return nullptr;

	usize		 FilesSize = sizeof(sys_cmsghdr) + FileCount * sizeof(wl_file);
	sys_cmsghdr *Files	   = Heap_AllocateA(Connection->Heap, FilesSize);
	*Files = (sys_cmsghdr){FilesSize, SYS_SOL_SOCKET, SYS_SCM_RIGHTS};
	return Files;
}

/// \pre Must hold \ref connection.OutLock.
static bool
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

	usize	   Size	   = WordCount * sizeof(wl_uint);
	sys_msghdr Message = {
		.IOVectors	   = &(sys_iovec){Words, Size},
		.IOVectorCount = 1,
		.Control	   = Files,
		.ControlSize   = Files->Length
	};

	while (true) {
		ssize Result =
			Sys_SendMsg(Connection->Socket, &Message, SYS_MSG_NOSIGNAL);

		switch (Result) {
			case -SYS_EINTR		:
			case -SYS_EIO		: continue;

			case -SYS_EPIPE		:
			case -SYS_ECONNRESET: return false;

			default:
				if (Result == Size) return true;
				Assert(false);
				return false;
		}
	}
}

/// \pre Must hold \ref connection.OutLock.
static bool
FlushInternal(connection *Connection)
{
	Assert(Connection);
	bool Success = Send(
		Connection,
		Connection->OutWordCount,
		Connection->OutFileCount,
		Connection->OutWords,
		Connection->OutFiles
	);
	if (Success) {
		Connection->OutWordCount = 0;
		Connection->OutFileCount = 0;
	}
	return Success;
}

/// \pre Must hold \ref connection.OutLock.
static bool
SendDirect(message *Message)
{
	return Send(
		Message->Connection,
		Message->WordCount,
		Message->FileCount,
		Message->Words,
		Message->Files
	);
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
		if (!FlushInternal(Connection)) {
			Platform_UnlockMutex(&Connection->OutLock);
			return false;
		}
	}

	if (WordCount > OUT_WORD_CAPACITY || FileCount > OUT_FILE_CAPACITY) {
		Message.Words =
			Heap_AllocateA(Connection->Heap, WordCount * sizeof(wl_uint));
		Message.Files  = AllocateFiles(Connection, FileCount);
		Message.Direct = true;
		*MessageOut	   = Message;
		return true;
	}

	Message.Words =
		Connection->OutWords + Connection->OutWordCount % OUT_WORD_CAPACITY;
	Message.Files =
		Connection->OutFiles + Connection->OutFileCount % OUT_FILE_CAPACITY;

	Connection->OutWordCount += WordCount;
	Connection->OutFileCount += FileCount;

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

	usize Count = (Size + sizeof(wl_uint) - 1) / sizeof(wl_uint);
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
	Message->Files->Data[Message->FileIndex++] = File;
}

void
EndMessage(message *Message)
{
	Assert(Message);
	if (Message->Direct) {
		SendDirect(Message);
		Heap_FreeA(Message->Words);
		if (Message->Files) Heap_FreeA(Message->Files);
	}
	Platform_UnlockMutex(&Message->Connection->OutLock);
	Mem_Set(Message, 0, sizeof(message));
}
