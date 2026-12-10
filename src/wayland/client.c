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
#include <util/scalar.h>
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
	if (Socket < 0) return -SYS_ECONNRESET;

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
	if (Result == -SYS_EAGAIN || Result == -SYS_EINPROGRESS) {
		if (!PollSocketForWrite(Socket, 100)) {
			s32			Error;
			sys_socklen ErrorLen = sizeof(Error);
			Result				 = Sys_GetSockOpt(
				Socket,
				SYS_SOL_SOCKET,
				SYS_SO_ERROR,
				&Error,
				&ErrorLen
			);
			if (Result == 0 && Error == 0) return Socket;
		}
	}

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

	string XdgRuntimeDir  = Platform_GetEnvParam(CStringL("XDG_RUNTIME_DIR"));
	string WaylandDisplay = Platform_GetEnvParam(CStringL("WAYLAND_DISPLAY"));
	if (WaylandDisplay.Length) {
		if (WaylandDisplay.Text[0] == '/') {
			Stack_Push();
			Socket = ConnectToSocketByName(WaylandDisplay);
			Stack_Pop();
			if (Socket >= 0) return Socket;
		} else if (XdgRuntimeDir.Length) {
			Stack_Push();
			Socket = ConnectToSocketByName(
				FStringL("%s/%s", XdgRuntimeDir, WaylandDisplay)
			);
			Stack_Pop();
			if (Socket >= 0) return Socket;
		}
	}

	if (XdgRuntimeDir.Length) {
		Stack_Push();
		Socket = ConnectToSocketByName(FStringL("%s/wayland-0", XdgRuntimeDir));
		Stack_Pop();
		if (Socket >= 0) return Socket;
	}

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

	usize BytesWritten = 0;

	while (true) {
		ssize Result =
			Sys_SendMsg(Socket, &Message, SYS_MSG_DONTWAIT | SYS_MSG_NOSIGNAL);

		switch (Result) {
			case -SYS_EINTR : break;
			case -SYS_EAGAIN: return -SYS_EAGAIN;

			default:
				if (Result <= 0) return -SYS_ECONNRESET;

				if (FilesSize) {
					CloseFiles(Files);
					FilesSize			= 0;
					Message.Control		= nullptr;
					Message.ControlSize = 0;
				}

				BytesWritten += Result;
				if (Result == Message.IOVectors[0].Length) {
					*DataSize = BytesWritten;
					return 0;
				}

				Assert(Result < Message.IOVectors[0].Length);
				Message.IOVectors[0].Length -= Result;
				Message.IOVectors[0].Base =
					(u08 *) Message.IOVectors[0].Base + Result;
		}
	}
}

static void *
CreateRingBuffer(void *Data, usize PageSize, usize PageCount)
{
	Assert(Data);

	sys_fd Fd = Sys_MemFdCreate("", SYS_MFD_CLOEXEC);
	if (Fd < 0) return nullptr;

	usize BufferSize = PageSize * PageCount;
	void *Buffer1 = nullptr, *Buffer2 = nullptr;

	s32 Result = Sys_FTruncate(Fd, BufferSize);
	if (Result < 0) goto cleanup;

	Buffer1 = Sys_MemMap(
		Data,
		BufferSize,
		SYS_PROT_READ | SYS_PROT_WRITE,
		SYS_MAP_FIXED | SYS_MAP_SHARED,
		Fd,
		0
	);
	if ((usize) Buffer1 >= (usize) -SYS_MAX_ERRNO) goto cleanup;

	Buffer2 = Sys_MemMap(
		(u08 *) Data + BufferSize,
		BufferSize,
		SYS_PROT_READ | SYS_PROT_WRITE,
		SYS_MAP_FIXED | SYS_MAP_SHARED,
		Fd,
		0
	);
	if ((usize) Buffer1 >= (usize) -SYS_MAX_ERRNO) goto cleanup;

	Sys_Close(Fd);
	return Buffer1;

cleanup:
	if ((usize) Buffer2 < (usize) -SYS_MAX_ERRNO)
		Sys_MemUnmap(Buffer2, BufferSize);
	if ((usize) Buffer1 < (usize) -SYS_MAX_ERRNO)
		Sys_MemUnmap(Buffer1, BufferSize);
	Sys_Close(Fd);
	return nullptr;
}

void
WakeReaders(client *Client)
{
	AtomicAddFetch(&Client->InRef, 1 << 1, ATOMIC_FENCE_STORE);
	s32 Result = Sys_Futex(
		&Client->InRef,
		SYS_FUTEX_WAKE | SYS_FUTEX_PRIVATE_FLAG,
		S32_MAX,
		nullptr,
		nullptr,
		0
	);
	Assert(Result >= 0);
}

bool
IsConnected(const client *Client)
{
	Assert(Client);
	return AtomicFetch(&Client->Socket, ATOMIC_FENCE_NONE) >= 0;
}

bool
Disconnect(client *Client)
{
	Assert(Client);
	sys_fd Socket = AtomicFetchOr(&Client->Socket, S32_MIN, ATOMIC_FENCE_NONE);
	if (Socket < 0) return false;
	Sys_Shutdown(Socket, SYS_SHUT_RDWR);
	WakeReaders(Client);
	return true;
}

void
ClientErrorV(const object *Object, u32 Code, string Format, va_list Args)
{
	Assert(Object);
	client *Client = ObjectClient(Object);

	Disconnect(Client);
	wl_display *WlDisplay = ClientDisplay(Client);

	void (*Error)(wl_display *, const wl_object *, u32, string) =
		AtomicFetch(&WlDisplay->Events->Error);

	if (Error) {
		Stack_Push();
		Error(
			WlDisplay,
			Object ? &Object->Wl : (const wl_object *) WlDisplay,
			Code,
			FVString(Format, Args)
		);
		Stack_Pop();
	}
}

static void
ClientError(client *Client, wl_client_error Code, char *Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);
	ClientErrorV(&Client->Display->Object, Code, CString(Format), Args);
	VA_End(Args);
}

client *
CreateClient(void)
{
	sys_fd Socket = ConnectToSocket();
	if (Socket < 0) return nullptr;

	usize PageSize = Platform_GetPageSize();

	usize HeapSize = 16 * 1024 * 1024;
	usize DataSize = HeapSize + 6 * PageSize;
	void *Data	   = Platform_AllocateMemory(DataSize);
	if (!Data) {
		Sys_Close(Socket);
		return nullptr;
	}

	// TODO: Auto-sizing heap
	heap   *Heap	   = Heap_Init(Data, HeapSize);
	client *Client	   = Heap_AllocateA(Heap, sizeof(client));
	Client->DataSize   = DataSize;
	Client->Heap	   = Heap;
	Client->BufferSize = PageSize;

	AtomicStore(&Client->Socket, Socket, ATOMIC_FENCE_NONE);
	AtomicStore(&Client->QueueCount, 0, ATOMIC_FENCE_NONE);

	Platform_CreateMutex(&Client->IdLock);
	for (usize I = 0; I < ARRAY_COUNT(Client->ObjectRefChunks); I++)
		AtomicStore(&Client->ObjectRefChunks[I], nullptr, ATOMIC_FENCE_NONE);
	InitObjects(Client);

	AtomicStore(&Client->InRef, 0, ATOMIC_FENCE_NONE);
	Client->InWordsBase = 0;
	Client->InFilesBase = 0;
	Client->InWordsSize = 0;
	Client->InFilesSize = 0;
	Client->InWords = CreateRingBuffer((u08 *) Data + HeapSize, PageSize, 1);
	Client->InFiles =
		CreateRingBuffer((u08 *) Data + HeapSize + 2 * PageSize, PageSize, 1);

	Platform_CreateMutex(&Client->OutLock);
	Client->OutWordsSize = 0;
	Client->OutWords =
		CreateRingBuffer((u08 *) Data + HeapSize * 4 + PageSize, PageSize, 1);
	Client->OutFiles.Length = sizeof(sys_cmsghdr);
	Client->OutFiles.Level	= SYS_SOL_SOCKET;
	Client->OutFiles.Type	= SYS_SCM_RIGHTS;

	AtomicFence(ATOMIC_FENCE_STORE);
	return Client;
}

void
DestroyClient(client *Client)
{
	Disconnect(Client);
	CloseFiles(&Client->OutFiles);

	ReleaseQueue(
		ToQueue(AtomicExchange(&Client->Display->Object.Wl.Queue, nullptr)),
		false
	);

	u32 QueueCount = AtomicFetch(&Client->QueueCount, ATOMIC_FENCE_FETCH);
	if (QueueCount) {
		ClientError(
			Client,
			WL_CLIENT_ERROR_NOT_ALL_QUEUES_DESTROYED,
			"cannot destroy the display until all %u other queues are "
			"destroyed",
			QueueCount
		);
		return;
	}

	Platform_DestroyMutex(&Client->OutLock);
	Platform_DestroyMutex(&Client->IdLock);

	Sys_Close(AtomicFetch(&Client->Socket, ATOMIC_FENCE_NONE) & S32_MAX);

	// TODO: Heap size helper
	Platform_FreeMemory(Client->Heap, Client->DataSize);
}

static s32
DoFlush(client *Client, void *Direct, s32 Timeout)
{
	Assert(Client);
	while (true) {
		void *Words =
			Client->OutWords + Client->OutWordsBase + Client->OutWordsSize;
		u16 WordsSize = Client->BufferSize - Client->OutWordsSize;
		s32 Result	  = WriteToSocket(
			AtomicFetch(&Client->Socket),
			Direct ? Direct : Words,
			&WordsSize,
			&Client->OutFiles
		);
		Client->OutWordsSize -= WordsSize;
		Client->OutWordsBase += WordsSize;
		Client->OutWordsBase &= Client->BufferSize - 1;
		if (Result == 0) return 0;

		if (Result == -SYS_EAGAIN)
			Result = PollSocketForWrite(AtomicFetch(&Client->Socket), Timeout);

		if (Result == -SYS_ETIMEDOUT) return -SYS_ETIMEDOUT;

		if (Result != 0) {
			if (Disconnect(Client))
				ClientError(
					Client,
					WL_CLIENT_ERROR_DISCONNECTED,
					"lost client to the wayland server"
				);
			return -SYS_ECONNRESET;
		}
	}
}

bool
Flush(client *Client, s32 Timeout)
{
	Assert(Client);
	Platform_LockMutex(&Client->OutLock);
	s32 Result = 0;
	if (Client->OutWordsSize) Result = DoFlush(Client, nullptr, Timeout);
	Platform_UnlockMutex(&Client->OutLock);
	return Result == 0;
}

bool
FlushInternal(client *Client, void *Direct)
{
	Assert(Client);
	s32 Result = DoFlush(Client, Direct, 50);

	if (Result == -SYS_ETIMEDOUT)
		ClientError(
			Client,
			WL_CLIENT_ERROR_WRITE_TIMEOUT,
			"request buffer could not be flushed"
		);

	return Result == 0;
}
