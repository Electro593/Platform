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
#include "macro.h"
#include "object.h"
#include "queue.h"
#include "timeout.h"

#include <platform/linux.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <util/string.h>
#include <wayland.h>
#include <wayland/core.h>

static bool
IsSocketConnected(sys_fd Socket)
{
	if (Socket < 0) return false;

	while (true) {
		sys_pollfd Poll	  = {.Fd = Socket};
		s32		   Result = Sys_Poll(&Poll, 1, 0);
		if (Result == -SYS_EINTR || Result == -SYS_EAGAIN) continue;
		Assert(Result >= 0);
		return !(Poll.RetEvents & (SYS_POLLHUP | SYS_POLLERR | SYS_POLLNVAL));
	}
}

static s32
PollSocketForRead(sys_fd Socket, sys_fd EventFd, timeout Timeout)
{
	if (Socket < 0) return -SYS_ECONNRESET;

	while (true) {
		s32 Remaining = Timeout.Milli;
		if (Timeout.Milli > 0 && !TimeoutRemainingMilli(Timeout, &Remaining))
			return -SYS_ETIMEDOUT;

		sys_pollfd PollFds[] = {
			{.Fd = Socket, .Events = SYS_POLLIN},
			{.Fd = EventFd, .Events = SYS_POLLIN}
		};
		s32 Result = Sys_Poll(PollFds, ARRAY_COUNT(PollFds), Remaining);

		if (Result == -SYS_EINTR) {
			if (!Timeout.Milli) return -SYS_ETIMEDOUT;
			continue;
		}

		if (Result < 0) return Result;

		if (PollFds[1].RetEvents & SYS_POLLIN) {
			u64 Value;
			Sys_Read(EventFd, &Value, sizeof(Value));
			return -SYS_EAGAIN;
		}

		if (PollFds[0].RetEvents & (SYS_POLLERR | SYS_POLLNVAL))
			return -SYS_ECONNRESET;

		if (PollFds[0].RetEvents & SYS_POLLIN) return 0;

		if (PollFds[0].RetEvents & SYS_POLLHUP) return -SYS_ECONNRESET;

		return -SYS_ETIMEDOUT;
	}
}

static s32
PollSocketForWrite(sys_fd Socket, timeout Timeout)
{
	if (Socket < 0) return -SYS_ECONNRESET;

	while (true) {
		s32 Remaining = Timeout.Milli;
		if (Timeout.Milli > 0 && !TimeoutRemainingMilli(Timeout, &Remaining))
			return -SYS_ETIMEDOUT;

		sys_pollfd Poll	  = {.Fd = Socket, .Events = SYS_POLLOUT};
		s32		   Result = Sys_Poll(&Poll, 1, Remaining);

		if (Result == -SYS_EINTR) {
			if (!Timeout.Milli) return -SYS_ETIMEDOUT;
			continue;
		}

		if (Result < 0) return Result;

		if (Poll.RetEvents & (SYS_POLLHUP | SYS_POLLERR | SYS_POLLNVAL))
			return -SYS_ECONNRESET;

		if (Poll.RetEvents & SYS_POLLOUT) return 0;
		return -SYS_ETIMEDOUT;
	}
}

sys_fd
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
		if (!PollSocketForWrite(Socket, StartTimeout(100))) {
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
ConnectToSocket(sys_fd Fd, string Name)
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
	return -SYS_ENOENT;

success:
	Stack_Pop();
	return Fd;
}

static s32
ReadFromSocket(
	sys_fd Socket,
	usize *WordsSize,
	usize *FilesSize,
	void  *Words,
	void  *Files
)
{
	if (Socket < 0) return -SYS_ECONNRESET;

	Assert(WordsSize);
	Assert(*WordsSize);
	Assert(FilesSize);
	Assert(Words);
	Assert(Files);
	Assert((usize) Files % sizeof(sys_fd) == 0);
	Assert(*FilesSize % sizeof(sys_fd) == 0);

	sys_cmsg   CMsg;
	sys_msghdr Message = {
		.IOVectors	   = &(sys_iovec){Words, *WordsSize},
		.IOVectorCount = 1,
		.Control	   = &CMsg,
		.ControlSize   = sizeof(CMsg)
	};

	while (true) {
		ssize Result = Sys_RecvMsg(
			Socket,
			&Message,
			SYS_MSG_DONTWAIT | SYS_MSG_CMSG_CLOEXEC
		);

		if (Result == -SYS_EINTR) continue;
		if (Result == -SYS_EAGAIN) return -SYS_EAGAIN;
		if (Result == -SYS_EBADF || Result == -SYS_ECONNRESET)
			return -SYS_ECONNRESET;

		Assert(Result >= 0);
		if (Result <= 0) return -SYS_ECONNRESET;

		usize		 FileBytesRead = 0;
		usize		 HeaderOffset  = 0;
		sys_cmsghdr *Header		   = nullptr;
		while (HeaderOffset < Message.ControlSize) {
			sys_cmsghdr *ControlHeader =
				(sys_cmsghdr *) ((u08 *) Message.Control + HeaderOffset);
			HeaderOffset += ALIGN_UP(ControlHeader->Length, sizeof(usize));
			if (ControlHeader->Type == SYS_SCM_RIGHTS) {
				Header = ControlHeader;
				break;
			}
		}

		bool CTrunc = Message.Flags & SYS_MSG_CTRUNC;
		Assert(!CTrunc);
		if (Header) {
			Assert(Header->Level == SYS_SOL_SOCKET);
			FileBytesRead = Header->Length - sizeof(sys_cmsghdr);
			Assert(FileBytesRead % sizeof(sys_fd) == 0);
			if (FileBytesRead > *FilesSize || CTrunc) {
				for (usize I = 0; I < FileBytesRead / sizeof(sys_fd); I++)
					Sys_Close(((sys_fd *) Header->Data)[I]);
				return -SYS_ENOMEM;
			}
			Mem_Cpy(Files, Header->Data, FileBytesRead);
		}
		if (CTrunc) return -SYS_ENOMEM;

		*WordsSize = Result;
		*FilesSize = FileBytesRead;
		return 0;
	}
}

static s32
WriteToSocket(
	sys_fd Socket,
	usize *WordsSize,
	usize *FilesSize,
	void  *Words,
	void  *Files
)
{
	if (Socket < 0) return -SYS_ECONNRESET;

	Assert(WordsSize);
	Assert(*WordsSize);
	Assert(FilesSize);
	Assert(Words);
	Assert(Files);
	Assert((usize) Files % sizeof(sys_fd) == 0);
	Assert(*FilesSize % sizeof(sys_fd) == 0);

	sys_iovec IoVec = {Words, *WordsSize};

	usize FileCount = *FilesSize / sizeof(sys_fd);
	if (FileCount > SYS_SCM_MAX_FD) {
		FileCount	 = SYS_SCM_MAX_FD;
		IoVec.Length = 1;
	}

	usize	 CmsgFilesSize = FileCount * sizeof(sys_fd);
	sys_cmsg Cmsg		   = {
		.Header = {
			sizeof(sys_cmsghdr) + CmsgFilesSize,
			SYS_SOL_SOCKET,
			SYS_SCM_RIGHTS
		}
	};
	Mem_Cpy(Cmsg.Header.Data, Files, CmsgFilesSize);

	sys_msghdr Message = {
		.IOVectors	   = &IoVec,
		.IOVectorCount = 1,
		.Control	   = &Cmsg,
		.ControlSize =
			*FilesSize
				? ALIGN_UP(Cmsg.Header.Length, sizeof(Cmsg.Header.Data[0]))
				: 0
	};

	while (true) {
		ssize Result =
			Sys_SendMsg(Socket, &Message, SYS_MSG_DONTWAIT | SYS_MSG_NOSIGNAL);

		if (Result == -SYS_EINTR) continue;
		if (Result == -SYS_EAGAIN) return -SYS_EAGAIN;
		if (Result == -SYS_EBADF
			|| Result == -SYS_EPIPE
			|| Result == -SYS_ECONNRESET)
			return -SYS_ECONNRESET;

		Assert(Result > 0);
		if (Result <= 0) return -SYS_ECONNRESET;

		for (usize I = 0; I < FileCount; I++) Sys_Close(((sys_fd *) Files)[I]);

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

	sys_fd Fd = Sys_MemFdCreate("", SYS_MFD_CLOEXEC);
	if (Fd < 0) return nullptr;

	usize BufferSize = PageSize * PageCount;
	void *Buffer1 = nullptr, *Buffer2 = nullptr;

	s32 Result = Sys_FTruncate(Fd, BufferSize);
	if (Result < 0) goto cleanup;

	Buffer1 = Sys_MMap(
		Data,
		BufferSize,
		SYS_PROT_READ | SYS_PROT_WRITE,
		SYS_MAP_FIXED | SYS_MAP_SHARED,
		Fd,
		0
	);
	if ((usize) Buffer1 >= (usize) -SYS_MAX_ERRNO) goto cleanup;

	Buffer2 = Sys_MMap(
		(u08 *) Data + BufferSize,
		BufferSize,
		SYS_PROT_READ | SYS_PROT_WRITE,
		SYS_MAP_FIXED | SYS_MAP_SHARED,
		Fd,
		0
	);
	if ((usize) Buffer2 >= (usize) -SYS_MAX_ERRNO) goto cleanup;

	Sys_Close(Fd);
	return Buffer1;

cleanup:
	if (Buffer2 && (usize) Buffer2 < (usize) -SYS_MAX_ERRNO)
		Sys_MUnmap(Buffer2, BufferSize);
	if (Buffer1 && (usize) Buffer1 < (usize) -SYS_MAX_ERRNO)
		Sys_MUnmap(Buffer1, BufferSize);
	Sys_Close(Fd);
	return nullptr;
}

void
WakeReaders(client *Client)
{
	AtomicFetchAdd(&Client->InSerial, 1 << 1, ATOMIC_FENCE_STORE);

	u64 Value = 1;
	Sys_Write(Client->EventFd, &Value, sizeof(Value));

	s32 Result = Sys_Futex(
		&Client->InSerial,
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

	sys_timespec Remaining;
	if (Timeout.Milli > 0 && !TimeoutRemainingTimespec(Timeout, &Remaining))
		return false;

	s32 Result = Sys_Futex(
		&Client->InSerial,
		SYS_FUTEX_WAIT | SYS_FUTEX_PRIVATE_FLAG,
		Serial,
		Timeout.Milli > 0 ? &Remaining : nullptr,
		nullptr,
		0
	);

	Assert(
		Result == 0
		|| Result == -SYS_ETIMEDOUT
		|| Result == -SYS_EINTR
		|| Result == -SYS_EAGAIN
	);

	return Result != -SYS_ETIMEDOUT;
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
	s32 Result = Sys_Futex(
		&Client->InSerial,
		SYS_FUTEX_WAKE | SYS_FUTEX_PRIVATE_FLAG,
		S32_MAX,
		nullptr,
		nullptr,
		0
	);
	Assert(Result >= 0);
}

client *
CreateClient(heap *Heap, sys_fd SocketFd, string SocketName)
{
	sys_fd Socket = ConnectToSocket(SocketFd, SocketName);
	if (Socket < 0) return nullptr;

	usize PageSize = Platform_GetPageSize();

	usize HeapSize = Heap ? 0 : 16 * 1024 * 1024;
	usize DataSize = HeapSize + 9 * PageSize;
	void *Data	   = Sys_MMap(
		nullptr,
		DataSize,
		SYS_PROT_READ | SYS_PROT_WRITE,
		SYS_MAP_PRIVATE | SYS_MAP_ANONYMOUS | SYS_MAP_NORESERVE,
		-1,
		0
	);
	if ((usize) Data >= (usize) -SYS_MAX_ERRNO) {
		Sys_Close(Socket);
		return nullptr;
	}

	// FUTURE: Auto-sizing heap
	if (!Heap) Heap = Heap_Init(Data, HeapSize);

	client *Client = Heap_AllocateA(Heap, sizeof(client));
	if (!Client) {
		Sys_MUnmap(Data, DataSize);
		Sys_Close(Socket);
		return nullptr;
	}

	*Client = (client){
		.DataSize	= DataSize,
		.Data		= Data,
		.Heap		= Heap,
		.PageExp	= IntrinBitScanReverse(PageSize),
		.BufferSize = PageSize,
		.Socket		= Socket,
		.EventFd	= Sys_EventFd2(0, SYS_EFD_NONBLOCK | SYS_EFD_CLOEXEC),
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
	Assert(Client->InFilesBase % sizeof(sys_fd) == 0);
	Assert(Client->InFilesSize % sizeof(sys_fd) == 0);
	for (usize I = 0; I < Client->InFilesSize / sizeof(sys_fd); I++)
		Sys_Close(((sys_fd *) (Client->InFiles + Client->InFilesBase))[I]);
	Client->InFilesSize = 0;

	if (Client->PartialEvent) {
		event *Event = Client->PartialEvent;
		if (Event->ObjectId) ReleaseObject(Client, Event->ObjectId, false);

		wl_file *Files		 = (wl_file *) (Event->Data + Event->WordCount);
		usize	 FilesNeeded = Client->EventFileBytesNeeded / sizeof(wl_file);
		for (usize I = 0; I < Event->FileCount - FilesNeeded; I++)
			Sys_Close(Files[I]);

		Client->PartialEvent = nullptr;
		Heap_FreeA(Event);
	}
	UnlockIn(Client);

	Platform_LockMutex(&Client->OutLock);
	Assert(Client->OutFilesBase % sizeof(sys_fd) == 0);
	Assert(Client->OutFilesSize % sizeof(sys_fd) == 0);
	for (usize I = 0; I < Client->OutFilesSize / sizeof(sys_fd); I++)
		Sys_Close(((sys_fd *) (Client->OutFiles + Client->OutFilesBase))[I]);
	Client->OutFilesSize = 0;
	Platform_UnlockMutex(&Client->OutLock);

	usize QueueCount = AtomicSubFetch(&Client->QueueCount, 1);
	if (QueueCount > 1)
		ClientError(
			Client,
			WL_CLIENT_ERROR_QUEUE_CLEANUP,
			"there are still %zu created queues which have not been destroyed",
			QueueCount - 1
		);

	ReleaseQueue(Client->DefaultQueue, true);
}

void
FreeClient(client *Client)
{
	Sys_Close(Client->EventFd);
	Sys_Close(AtomicFetch(&Client->Socket, ATOMIC_FENCE_NONE) & S32_MAX);

	Platform_DestroyMutex(&Client->OutLock);
	Platform_DestroyMutex(&Client->IdLock);
	Platform_DestroyMutex(&Client->QueueLock);
	Platform_DestroyMutex(&Client->RegistrationLock);

	FreeDisplayObject(Client);

	void *Data	   = Client->Data;
	usize DataSize = Client->DataSize;

	Heap_FreeA(Client);
	Sys_MUnmap(Data, DataSize);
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

		if (Result == -SYS_ENOMEM) {
			ClientError(
				Client,
				WL_CLIENT_ERROR_BUFFER_OVERFLOW,
				"the server sent too many files before the next message"
			);
			return nullptr;
		}

		if (Result == -SYS_EAGAIN)
			Result = PollSocketForRead(
				AtomicFetch(&Client->Socket, ATOMIC_FENCE_NONE),
				Client->EventFd,
				Timeout
			);

		if (Result == -SYS_ETIMEDOUT) return nullptr;

		if (Result != -SYS_EAGAIN) {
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

		if (Result == -SYS_EAGAIN)
			Result = PollSocketForWrite(
				AtomicFetch(&Client->Socket, ATOMIC_FENCE_NONE),
				Timeout
			);

		if (Result == -SYS_ETIMEDOUT) return -SYS_ETIMEDOUT;

		if (Result) {
			if (Disconnect(Client))
				ClientError(
					Client,
					WL_CLIENT_ERROR_DISCONNECTED,
					"lost connection to the wayland server"
				);
			return -SYS_ECONNRESET;
		}
	}

	return -SYS_ECONNRESET;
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
