/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "client.h"

#include "event.h"
#include "macro.h"
#include "object.h"
#include "queue.h"
#include "timeout.h"

#include <linux.h>
#include <os.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <util/string.h>
#include <wayland/protocol/core.h>
#include <wayland/wire.h>

static bool
IsSocketConnected(linux_fd Socket)
{
	if (Socket < 0) return false;

	while (true) {
		linux_pollfd Poll	= {.Fd = Socket};
		s32			 Result = LinuxPoll(&Poll, 1, 0);
		if (Result == -LINUX_EINTR || Result == -LINUX_EAGAIN) continue;
		Assert(Result >= 0);
		return !(
			Poll.RetEvents & (LINUX_POLLHUP | LINUX_POLLERR | LINUX_POLLNVAL)
		);
	}
}

static s32
PollSocketForRead(linux_fd Socket, linux_fd EventFd, timeout Timeout)
{
	if (Socket < 0) return -LINUX_ECONNRESET;

	while (true) {
		s32 Remaining = Timeout.Milli;
		if (Timeout.Milli > 0 && !TimeoutRemainingMilli(Timeout, &Remaining))
			return -LINUX_ETIMEDOUT;

		linux_pollfd PollFds[] = {
			{.Fd = Socket, .Events = LINUX_POLLIN},
			{.Fd = EventFd, .Events = LINUX_POLLIN}
		};
		s32 Result = LinuxPoll(PollFds, ARRAY_COUNT(PollFds), Remaining);

		if (Result == -LINUX_EINTR) {
			if (!Timeout.Milli) return -LINUX_ETIMEDOUT;
			continue;
		}

		if (Result < 0) return Result;

		u64 Event = 0;
		if (PollFds[1].RetEvents & LINUX_POLLIN)
			LinuxRead(EventFd, &Event, sizeof(Event));

		if (PollFds[0].RetEvents & (LINUX_POLLERR | LINUX_POLLNVAL))
			return -LINUX_ECONNRESET;

		if (PollFds[0].RetEvents & LINUX_POLLIN) return 0;

		if (PollFds[0].RetEvents & LINUX_POLLHUP) return -LINUX_ECONNRESET;

		if (Event) return -LINUX_EAGAIN;
		return -LINUX_ETIMEDOUT;
	}
}

static s32
PollSocketForWrite(linux_fd Socket, timeout Timeout)
{
	if (Socket < 0) return -LINUX_ECONNRESET;

	while (true) {
		s32 Remaining = Timeout.Milli;
		if (Timeout.Milli > 0 && !TimeoutRemainingMilli(Timeout, &Remaining))
			return -LINUX_ETIMEDOUT;

		linux_pollfd Poll	= {.Fd = Socket, .Events = LINUX_POLLOUT};
		s32			 Result = LinuxPoll(&Poll, 1, Remaining);

		if (Result == -LINUX_EINTR) {
			if (!Timeout.Milli) return -LINUX_ETIMEDOUT;
			continue;
		}

		if (Result < 0) return Result;

		if (Poll.RetEvents & (LINUX_POLLHUP | LINUX_POLLERR | LINUX_POLLNVAL))
			return -LINUX_ECONNRESET;

		if (Poll.RetEvents & LINUX_POLLOUT) return 0;
		return -LINUX_ETIMEDOUT;
	}
}

linux_fd
ConnectToSocketByName(string Name)
{
	linux_sockaddr_unix Address;
	if (Name.Length >= sizeof(Address.Data)) return -LINUX_EINVAL;

	linux_fd Socket = LinuxSocket(
		LINUX_ADDRESS_FAMILY_UNIX,
		LINUX_SOCK_STREAM | LINUX_SOCK_NONBLOCK,
		0
	);
	if (Socket < 0) return Socket;

	Address.Family = LINUX_ADDRESS_FAMILY_UNIX;
	Mem_Cpy(Address.Data, Name.Text, Name.Length);
	Address.Data[Name.Length] = 0;

	s32 Result =
		LinuxConnect(Socket, (linux_sockaddr *) &Address, sizeof(Address));
	if (Result == 0) return Socket;
	if (Result == -LINUX_EAGAIN || Result == -LINUX_EINPROGRESS) {
		if (!PollSocketForWrite(Socket, StartTimeout(100))) {
			s32			  Error;
			linux_socklen ErrorLen = sizeof(Error);
			Result				   = LinuxGetSockOpt(
				Socket,
				LINUX_SOL_SOCKET,
				LINUX_SO_ERROR,
				&Error,
				&ErrorLen
			);
			if (Result == 0 && Error == 0) return Socket;
		}
	}

	LinuxClose(Socket);
	return -LINUX_EINVAL;
}

static linux_fd
ConnectToSocket(linux_fd Fd, string Name)
{
	Stack_Push();

	if (Fd >= 0) {
		if (IsSocketConnected(Fd)) goto success;
		else goto error;
	}

	string XdgRuntimeDir = Platform_GetEnvParam(STR("XDG_RUNTIME_DIR"));
	if (Name.Length) {
		if (!Name.Text) goto error;
		if (Name.Text[0] == '/') {
			Fd = ConnectToSocketByName(Name);
			if (Fd >= 0) goto success;
		} else if (XdgRuntimeDir.Length) {
			Fd = ConnectToSocketByName(FStringL("%s/%s", XdgRuntimeDir, Name));
			if (Fd >= 0) goto success;
		}
		goto error;
	}

	string WaylandSocket = Platform_GetEnvParam(STR("WAYLAND_SOCKET"));
	if (String_TryParseS32(WaylandSocket, &Fd) && IsSocketConnected(Fd)) {
		Platform_SetProcEnvParam(STR("WAYLAND_SOCKET"), NString());
		goto success;
	}

	Name = Platform_GetEnvParam(STR("WAYLAND_DISPLAY"));
	if (Name.Length) {
		if (Name.Text[0] == '/') {
			Fd = ConnectToSocketByName(Name);
			if (Fd >= 0) goto success;
		} else if (XdgRuntimeDir.Length) {
			Fd = ConnectToSocketByName(FStringL("%s/%s", XdgRuntimeDir, Name));
			if (Fd >= 0) goto success;
		}
	}

	if (XdgRuntimeDir.Length) {
		Fd = ConnectToSocketByName(FStringL("%s/wayland-0", XdgRuntimeDir));
		if (Fd >= 0) goto success;
	}

error:
	Stack_Pop();
	return -LINUX_ENOENT;

success:
	Stack_Pop();
	return Fd;
}

static s32
ReadFromSocket(
	linux_fd Socket,
	usize	*WordsSize,
	usize	*FilesSize,
	void	*Words,
	void	*Files
)
{
	if (Socket < 0) return -LINUX_ECONNRESET;

	Assert(WordsSize);
	Assert(*WordsSize);
	Assert(FilesSize);
	Assert(Words);
	Assert(Files);
	Assert((usize) Files % sizeof(linux_fd) == 0);
	Assert(*FilesSize % sizeof(linux_fd) == 0);

	linux_cmsg	 CMsg;
	linux_msghdr Message = {
		.IOVectors	   = &(linux_iovec){Words, *WordsSize},
		.IOVectorCount = 1,
		.Control	   = &CMsg,
		.ControlSize   = sizeof(CMsg)
	};

	while (true) {
		ssize Result = LinuxRecvMsg(
			Socket,
			&Message,
			LINUX_MSG_DONTWAIT | LINUX_MSG_CMSG_CLOEXEC
		);

		if (Result == -LINUX_EINTR) continue;
		if (Result == -LINUX_EAGAIN) return -LINUX_EAGAIN;
		if (Result == -LINUX_EBADF || Result == -LINUX_ECONNRESET)
			return -LINUX_ECONNRESET;

		Assert(Result >= 0);
		if (Result <= 0) return -LINUX_ECONNRESET;

		usize		   FileBytesRead = 0;
		usize		   HeaderOffset	 = 0;
		linux_cmsghdr *Header		 = nullptr;
		while (HeaderOffset < Message.ControlSize) {
			linux_cmsghdr *ControlHeader =
				(linux_cmsghdr *) ((u08 *) Message.Control + HeaderOffset);
			HeaderOffset += ALIGN_UP(ControlHeader->Length, sizeof(usize));
			if (ControlHeader->Type == LINUX_SCM_RIGHTS) {
				Header = ControlHeader;
				break;
			}
		}

		bool CTrunc = Message.Flags & LINUX_MSG_CTRUNC;
		Assert(!CTrunc);
		if (Header) {
			Assert(Header->Level == LINUX_SOL_SOCKET);
			FileBytesRead = Header->Length - sizeof(linux_cmsghdr);
			Assert(FileBytesRead % sizeof(linux_fd) == 0);
			if (FileBytesRead > *FilesSize || CTrunc) {
				for (usize I = 0; I < FileBytesRead / sizeof(linux_fd); I++)
					LinuxClose(((linux_fd *) Header->Data)[I]);
				return -LINUX_ENOMEM;
			}
			Mem_Cpy(Files, Header->Data, FileBytesRead);
		}
		if (CTrunc) return -LINUX_ENOMEM;

		*WordsSize = Result;
		*FilesSize = FileBytesRead;
		return 0;
	}
}

static s32
WriteToSocket(
	linux_fd Socket,
	usize	*WordsSize,
	usize	*FilesSize,
	void	*Words,
	void	*Files
)
{
	if (Socket < 0) return -LINUX_ECONNRESET;

	Assert(WordsSize);
	Assert(*WordsSize);
	Assert(FilesSize);
	Assert(Words);
	Assert(Files);
	Assert((usize) Files % sizeof(linux_fd) == 0);
	Assert(*FilesSize % sizeof(linux_fd) == 0);

	linux_iovec IoVec = {Words, *WordsSize};

	usize FileCount = *FilesSize / sizeof(linux_fd);
	if (FileCount > LINUX_SCM_MAX_FD) {
		FileCount	 = LINUX_SCM_MAX_FD;
		IoVec.Length = 1;
	}

	usize	   CmsgFilesSize = FileCount * sizeof(linux_fd);
	linux_cmsg Cmsg			 = {
		.Header = {
			sizeof(linux_cmsghdr) + CmsgFilesSize,
			LINUX_SOL_SOCKET,
			LINUX_SCM_RIGHTS
		}
	};
	Mem_Cpy(Cmsg.Header.Data, Files, CmsgFilesSize);

	linux_msghdr Message = {
		.IOVectors	   = &IoVec,
		.IOVectorCount = 1,
		.Control	   = &Cmsg,
		.ControlSize =
			*FilesSize
				? ALIGN_UP(Cmsg.Header.Length, sizeof(Cmsg.Header.Data[0]))
				: 0
	};

	while (true) {
		ssize Result = LinuxSendMsg(
			Socket,
			&Message,
			LINUX_MSG_DONTWAIT | LINUX_MSG_NOSIGNAL
		);

		if (Result == -LINUX_EINTR) continue;
		if (Result == -LINUX_EAGAIN) return -LINUX_EAGAIN;
		if (Result == -LINUX_EBADF
			|| Result == -LINUX_EPIPE
			|| Result == -LINUX_ECONNRESET)
			return -LINUX_ECONNRESET;

		Assert(Result > 0);
		if (Result <= 0) return -LINUX_ECONNRESET;

		for (usize I = 0; I < FileCount; I++)
			LinuxClose(((linux_fd *) Files)[I]);

		Assert((usize) Result <= Message.IOVectors[0].Length);
		*WordsSize = Result;
		*FilesSize = CmsgFilesSize;
		return 0;
	}
}

static void *
CreateRingBuffer(void *Data, usize PageSize, usize PageCount)
{
	Assert(Data);

	linux_fd Fd = LinuxMemFdCreate("", LINUX_MFD_CLOEXEC);
	if (Fd < 0) return nullptr;

	usize BufferSize = PageSize * PageCount;
	void *Buffer1 = nullptr, *Buffer2 = nullptr;

	s32 Result = LinuxFTruncate(Fd, BufferSize);
	if (Result < 0) goto cleanup;

	Buffer1 = LinuxMMap(
		Data,
		BufferSize,
		LINUX_PROT_READ | LINUX_PROT_WRITE,
		LINUX_MAP_FIXED | LINUX_MAP_SHARED,
		Fd,
		0
	);
	if ((usize) Buffer1 >= (usize) -LINUX_MAX_ERRNO) goto cleanup;

	Buffer2 = LinuxMMap(
		(u08 *) Data + BufferSize,
		BufferSize,
		LINUX_PROT_READ | LINUX_PROT_WRITE,
		LINUX_MAP_FIXED | LINUX_MAP_SHARED,
		Fd,
		0
	);
	if ((usize) Buffer2 >= (usize) -LINUX_MAX_ERRNO) goto cleanup;

	LinuxClose(Fd);
	return Buffer1;

cleanup:
	if (Buffer2 && (usize) Buffer2 < (usize) -LINUX_MAX_ERRNO)
		LinuxMUnmap(Buffer2, BufferSize);
	if (Buffer1 && (usize) Buffer1 < (usize) -LINUX_MAX_ERRNO)
		LinuxMUnmap(Buffer1, BufferSize);
	LinuxClose(Fd);
	return nullptr;
}

void
WakeReaders(client *Client)
{
	AtomicFetchAdd(&Client->InSerial, 1 << 1, ATOMIC_FENCE_STORE);

	u64 Value = 1;
	LinuxWrite(Client->EventFd, &Value, sizeof(Value));

	s32 Result = LinuxFutex(
		&Client->InSerial,
		LINUX_FUTEX_WAKE | LINUX_FUTEX_PRIVATE_FLAG,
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
	linux_fd Socket =
		AtomicFetchOr(&Client->Socket, S32_MIN, ATOMIC_FENCE_NONE);
	if (Socket < 0) return false;
	LinuxShutdown(Socket, LINUX_SHUT_RDWR);
	WakeReaders(Client);
	return true;
}

void
ClientErrorV(
	client		   *Client,
	const object   *Object,
	wl_client_error Code,
	string			Format,
	va_list			Args
)
{
	Disconnect(Client);
	if (!Client->Display) return;

	wl_client_error OldCode = WL_CLIENT_ERROR_NONE;
	AtomicCompareExchangeStrong(
		&Client->ClientError,
		&OldCode,
		Code,
		ATOMIC_FENCE_STORE
	);

	wl_client_error_callback HandleError = AtomicFetch(&Client->HandleError);
	if (!HandleError) return;

	Stack_Push();
	HandleError(
		ClientDisplay(Client),
		Object ? &Object->Wl : nullptr,
		Code,
		FVString(Format, Args)
	);
	Stack_Pop();
}

void
ClientError(client *Client, wl_client_error Code, char *Format, ...)
{
	va_list Args;
	VA_Start(Args, Format);
	ClientErrorV(
		Client,
		Client->Display ? &Client->Display->Object : nullptr,
		Code,
		CString(Format),
		Args
	);
	VA_End(Args);
}

bool
TryLockIn(client *Client, u32 *Serial)
{
	while (!(*Serial & 1)) {
		bool Success = AtomicCompareExchange(
			&Client->InSerial,
			Serial,
			*Serial | 1,
			ATOMIC_FENCE_FETCH
		);

		if (Success) return true;
	}

	return false;
}

bool
WaitOnIn(client *Client, u32 Serial, timeout Timeout)
{
	if (!Timeout.Milli) return false;

	linux_timespec Remaining;
	if (Timeout.Milli > 0 && !TimeoutRemainingTimespec(Timeout, &Remaining))
		return false;

	s32 Result = LinuxFutex(
		&Client->InSerial,
		LINUX_FUTEX_WAIT | LINUX_FUTEX_PRIVATE_FLAG,
		Serial,
		Timeout.Milli > 0 ? &Remaining : nullptr,
		nullptr,
		0
	);

	Assert(
		Result == 0
		|| Result == -LINUX_ETIMEDOUT
		|| Result == -LINUX_EINTR
		|| Result == -LINUX_EAGAIN
	);

	return Result != -LINUX_ETIMEDOUT;
}

static bool
LockIn(client *Client, timeout Timeout)
{
	while (true) {
		u32 Serial = AtomicFetch(&Client->InSerial);
		if (TryLockIn(Client, &Serial)) return true;
		if (!WaitOnIn(Client, Serial, Timeout)) return false;
	}
}

void
UnlockIn(client *Client)
{
	AtomicFetchAdd(&Client->InSerial, 1, ATOMIC_FENCE_STORE);
	s32 Result = LinuxFutex(
		&Client->InSerial,
		LINUX_FUTEX_WAKE | LINUX_FUTEX_PRIVATE_FLAG,
		S32_MAX,
		nullptr,
		nullptr,
		0
	);
	Assert(Result >= 0);
}

client *
CreateClient(heap *Heap, linux_fd SocketFd, string SocketName)
{
	linux_fd Socket = ConnectToSocket(SocketFd, SocketName);
	if (Socket < 0) return nullptr;

	usize PageSize = GetOsPageSize();
	usize HeapSize = Heap ? 0 : 16 * 1024 * 1024;
	usize DataSize = HeapSize + 9 * PageSize;
	void *Data	   = LinuxMMap(
		nullptr,
		DataSize,
		LINUX_PROT_READ | LINUX_PROT_WRITE,
		LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS | LINUX_MAP_NORESERVE,
		-1,
		0
	);
	if ((usize) Data >= (usize) -LINUX_MAX_ERRNO) {
		LinuxClose(Socket);
		return nullptr;
	}

	// FUTURE: Auto-sizing heap
	if (!Heap) Heap = Heap_Init(Data, HeapSize);

	client *Client = Heap_AllocateA(Heap, sizeof(client));
	if (!Client) {
		LinuxMUnmap(Data, DataSize);
		LinuxClose(Socket);
		return nullptr;
	}

	*Client = (client){
		.DataSize	= DataSize,
		.Data		= Data,
		.Heap		= Heap,
		.PageExp	= IntrinBitScanReverse(PageSize),
		.BufferSize = PageSize,
		.Socket		= Socket,
		.EventFd	= LinuxEventFd2(0, LINUX_EFD_NONBLOCK | LINUX_EFD_CLOEXEC),
		.RegisteredInterfaces = (void *) ((u08 *) Data + HeapSize),
		.QueueCount			  = 1,
		.InWords			  = CreateRingBuffer(
			(u08 *) Data + HeapSize + 1 * PageSize,
			PageSize,
			1
		),
		.InFiles = CreateRingBuffer(
			(u08 *) Data + HeapSize + 3 * PageSize,
			PageSize,
			1
		),
		.OutWords = CreateRingBuffer(
			(u08 *) Data + HeapSize + 5 * PageSize,
			PageSize,
			1
		),
		.OutFiles = CreateRingBuffer(
			(u08 *) Data + HeapSize + 7 * PageSize,
			PageSize,
			1
		)
	};

	Platform_CreateMutex(&Client->RegistrationLock);
	Platform_CreateMutex(&Client->QueueLock);
	Platform_CreateMutex(&Client->IdLock);
	Platform_CreateMutex(&Client->OutLock);

	if (Client->EventFd < 0
		|| !Client->RegisteredInterfaces
		|| !Client->InWords
		|| !Client->InFiles
		|| !Client->OutWords
		|| !Client->OutFiles)
	{
		FreeClient(Client);
		return nullptr;
	}

	Client->DefaultQueue = CreateQueue(Client);
	if (!Client->DefaultQueue) {
		FreeClient(Client);
		return nullptr;
	}

	Client->Display = CreateDisplayObject(Client);
	if (!Client->Display) {
		ReleaseQueue(Client->DefaultQueue, true);
		FreeClient(Client);
		return nullptr;
	}

	AcquireQueue(Client->DefaultQueue);
	AtomicFence(ATOMIC_FENCE_STORE);
	return Client;
}

void
DestroyClient(client *Client)
{
	Disconnect(Client);

	LockIn(Client, StartTimeout(-1));
	Assert(Client->InFilesBase % sizeof(linux_fd) == 0);
	Assert(Client->InFilesSize % sizeof(linux_fd) == 0);
	for (usize I = 0; I < Client->InFilesSize / sizeof(linux_fd); I++)
		LinuxClose(((linux_fd *) (Client->InFiles + Client->InFilesBase))[I]);
	Client->InFilesSize = 0;

	if (Client->PartialEvent) {
		event *Event = Client->PartialEvent;
		if (Event->ObjectId) ReleaseObject(Client, Event->ObjectId, false);

		wl_file *Files		 = (wl_file *) (Event->Data + Event->WordCount);
		usize	 FilesNeeded = Client->EventFileBytesNeeded / sizeof(wl_file);
		for (usize I = 0; I < Event->FileCount - FilesNeeded; I++)
			LinuxClose(Files[I]);

		Client->PartialEvent = nullptr;
		Heap_FreeA(Event);
	}
	UnlockIn(Client);

	Platform_LockMutex(&Client->OutLock);
	Assert(Client->OutFilesBase % sizeof(linux_fd) == 0);
	Assert(Client->OutFilesSize % sizeof(linux_fd) == 0);
	for (usize I = 0; I < Client->OutFilesSize / sizeof(linux_fd); I++)
		LinuxClose(((linux_fd *) (Client->OutFiles + Client->OutFilesBase))[I]);
	Client->OutFilesSize = 0;
	Platform_UnlockMutex(&Client->OutLock);

	ReleaseQueue(Client->DefaultQueue, true);
}

void
FreeClient(client *Client)
{
	LinuxClose(Client->EventFd);
	LinuxClose(AtomicFetch(&Client->Socket, ATOMIC_FENCE_NONE) & S32_MAX);

	Platform_DestroyMutex(&Client->OutLock);
	Platform_DestroyMutex(&Client->IdLock);
	Platform_DestroyMutex(&Client->QueueLock);
	Platform_DestroyMutex(&Client->RegistrationLock);

	FreeDisplayObject(Client);

	void *Data	   = Client->Data;
	usize DataSize = Client->DataSize;

	Heap_FreeA(Client);
	LinuxMUnmap(Data, DataSize);
}

void
RegisterInterface(client *Client, const wl_interface *Interface)
{
	Assert(Interface);
	Platform_LockMutex(&Client->RegistrationLock);

	if (FindInterface(Client, Interface->Name)) {
		Platform_UnlockMutex(&Client->RegistrationLock);
		return;
	}

	usize Count = AtomicFetch(&Client->RegisteredInterfaceCount);
	usize MaxInterfaces =
		Client->BufferSize / sizeof(Client->RegisteredInterfaces[0]);

	if (Count == MaxInterfaces) {
		ClientError(
			Client,
			WL_CLIENT_ERROR_TOO_MANY_INTERFACES,
			"cannot register more than %zu custom interfaces",
			MaxInterfaces
		);
		Platform_UnlockMutex(&Client->RegistrationLock);
		return;
	}

	Client->RegisteredInterfaces[Count] = Interface;
	AtomicFetchAdd(&Client->RegisteredInterfaceCount, 1, ATOMIC_FENCE_STORE);

	Platform_UnlockMutex(&Client->RegistrationLock);
}

const wl_interface *
FindInterface(client *Client, string Name)
{
	if (!Name.Length) return nullptr;

	const wl_interface *Interface = WL_INTERFACES_START;
	while (Interface < WL_INTERFACES_END) {
		if (!String_Cmp(Interface->Name, Name)) return Interface;
		Interface++;
	}

	usize InterfaceCount = AtomicFetch(&Client->RegisteredInterfaceCount);
	for (usize I = 0; I < InterfaceCount; I++)
		if (!String_Cmp(Client->RegisteredInterfaces[I]->Name, Name))
			return Client->RegisteredInterfaces[I];

	return nullptr;
}

event *
PollInternal(client *Client, timeout Timeout)
{
	Assert(Client);

	while (IsConnected(Client)) {
		event *Event = ReadEvent(Client);
		if (Event) return Event;

		if (Client->InWordsSize == Client->BufferSize) {
			ClientError(
				Client,
				WL_CLIENT_ERROR_BUFFER_OVERFLOW,
				"the server sent too much data before the next file descriptor"
			);
			return nullptr;
		}

		usize WordsSize = Client->BufferSize - Client->InWordsSize;
		usize FilesSize = Client->BufferSize - Client->InFilesSize;
		s32	  Result	= ReadFromSocket(
			AtomicFetch(&Client->Socket, ATOMIC_FENCE_NONE),
			&WordsSize,
			&FilesSize,
			Client->InWords + Client->InWordsBase + Client->InWordsSize,
			Client->InFiles + Client->InFilesBase + Client->InFilesSize
		);

		if (!Result) {
			Client->InWordsSize += WordsSize;
			Client->InFilesSize += FilesSize;
		}

		if (Result == -LINUX_ENOMEM) {
			ClientError(
				Client,
				WL_CLIENT_ERROR_BUFFER_OVERFLOW,
				"the server sent too many files before the next message"
			);
			return nullptr;
		}

		if (Result == -LINUX_EAGAIN) {
			Flush(Client, StartTimeout(0));
			Result = PollSocketForRead(
				AtomicFetch(&Client->Socket, ATOMIC_FENCE_NONE),
				Client->EventFd,
				Timeout
			);
		}

		if (Result == -LINUX_EAGAIN) return nullptr;
		if (Result == -LINUX_ETIMEDOUT) return nullptr;

		if (Result) {
			if (Disconnect(Client))
				ClientError(
					Client,
					WL_CLIENT_ERROR_DISCONNECTED,
					"lost connection to the wayland server"
				);
			return nullptr;
		}
	}

	return nullptr;
}

s32
FlushInternal(client *Client, timeout Timeout)
{
	Assert(Client);

	while (IsConnected(Client)) {
		if (!Client->OutWordsSize) return 0;

		usize WordsSize = Client->OutWordsSize;
		usize FilesSize = Client->OutFilesSize;
		s32	  Result	= WriteToSocket(
			AtomicFetch(&Client->Socket),
			&WordsSize,
			&FilesSize,
			Client->OutWords + Client->OutWordsBase,
			Client->OutFiles + Client->OutFilesBase
		);

		if (!Result) {
			Client->OutWordsSize -= WordsSize;
			Client->OutFilesSize -= FilesSize;
			Client->OutWordsBase += WordsSize;
			Client->OutFilesBase += FilesSize;
			Client->OutWordsBase &= Client->BufferSize - 1;
			Client->OutFilesBase &= Client->BufferSize - 1;
		}

		if (Result == -LINUX_EAGAIN)
			Result = PollSocketForWrite(
				AtomicFetch(&Client->Socket, ATOMIC_FENCE_NONE),
				Timeout
			);

		if (Result == -LINUX_ETIMEDOUT) return -LINUX_ETIMEDOUT;

		if (Result) {
			if (Disconnect(Client))
				ClientError(
					Client,
					WL_CLIENT_ERROR_DISCONNECTED,
					"lost connection to the wayland server"
				);
			return -LINUX_ECONNRESET;
		}
	}

	return -LINUX_ECONNRESET;
}

bool
Flush(client *Client, timeout Timeout)
{
	Assert(Client);
	Platform_LockMutex(&Client->OutLock);
	s32 Result = 0;
	if (Client->OutWordsSize) Result = FlushInternal(Client, Timeout);
	Platform_UnlockMutex(&Client->OutLock);
	return Result == 0;
}
