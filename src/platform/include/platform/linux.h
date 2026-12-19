/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <shared.h>

#if X64

typedef s32 sys_fd;

	#define SYS_FILE_NONE (u32)(-1)
	#define SYS_FILE_IN	  (u32)(0)
	#define SYS_FILE_OUT  (u32)(1)
	#define SYS_FILE_ERR  (u32)(2)

typedef enum sys_prot {
	SYS_PROT_NONE  = 0x0,
	SYS_PROT_READ  = 0x1,
	SYS_PROT_WRITE = 0x2,
	SYS_PROT_EXEC  = 0x4,
} sys_prot;

	#define SYS_SEEK_BEGINNING 0
	#define SYS_SEEK_CURRENT   1
	#define SYS_SEEK_END	   2

typedef enum sys_map {
	SYS_MAP_SHARED		  = 0x0000001,
	SYS_MAP_PRIVATE		  = 0x0000002,
	SYS_MAP_FIXED		  = 0x0000010,
	SYS_MAP_ANONYMOUS	  = 0x0000020,
	SYS_MAP_32BIT		  = 0x0000040,
	SYS_MAP_GROWSDOWN	  = 0x0000100,
	SYS_MAP_DENYWRITE	  = 0x0000800,
	SYS_MAP_EXECUTABLE	  = 0x0001000,
	SYS_MAP_LOCKED		  = 0x0002000,
	SYS_MAP_NORESERVE	  = 0x0004000,
	SYS_MAP_POPULATE	  = 0x0008000,
	SYS_MAP_NONBLOCK	  = 0x0010000,
	SYS_MAP_STACK		  = 0x0020000,
	SYS_MAP_UNINITIALIZED = 0x4000000,
} sys_map;

typedef enum sys_errno {
	SYS_EPERM	= 1,  /* Operation not permitted */
	SYS_ENOENT	= 2,  /* No such file or directory */
	SYS_ESRCH	= 3,  /* No such process */
	SYS_EINTR	= 4,  /* Interrupted system call */
	SYS_EIO		= 5,  /* I/O error */
	SYS_ENXIO	= 6,  /* No such device or address */
	SYS_E2BIG	= 7,  /* Argument list too long */
	SYS_ENOEXEC = 8,  /* Exec format error */
	SYS_EBADF	= 9,  /* Bad file number */
	SYS_ECHILD	= 10, /* No child processes */
	SYS_EAGAIN	= 11, /* Try again */
	SYS_ENOMEM	= 12, /* Out of memory */
	SYS_EACCES	= 13, /* Permission denied */
	SYS_EFAULT	= 14, /* Bad address */
	SYS_ENOTBLK = 15, /* Block device required */
	SYS_EBUSY	= 16, /* Device or resource busy */
	SYS_EEXIST	= 17, /* File exists */
	SYS_EXDEV	= 18, /* Cross-device link */
	SYS_ENODEV	= 19, /* No such device */
	SYS_ENOTDIR = 20, /* Not a directory */
	SYS_EISDIR	= 21, /* Is a directory */
	SYS_EINVAL	= 22, /* Invalid argument */
	SYS_ENFILE	= 23, /* File table overflow */
	SYS_EMFILE	= 24, /* Too many open files */
	SYS_ENOTTY	= 25, /* Not a typewriter */
	SYS_ETXTBSY = 26, /* Text file busy */
	SYS_EFBIG	= 27, /* File too large */
	SYS_ENOSPC	= 28, /* No space left on device */
	SYS_ESPIPE	= 29, /* Illegal seek */
	SYS_EROFS	= 30, /* Read-only file system */
	SYS_EMLINK	= 31, /* Too many links */
	SYS_EPIPE	= 32, /* Broken pipe */
	SYS_EDOM	= 33, /* Math argument out of domain of func */
	SYS_ERANGE	= 34, /* Math result not representable */

	SYS_EDEADLK		 = 35, /* Resource deadlock would occur */
	SYS_ENAMETOOLONG = 36, /* File name too long */
	SYS_ENOLCK		 = 37, /* No record locks available */
	SYS_ENOSYS		 = 38, /* Invalid system call number */

	SYS_ECONNRESET	= 104,
	SYS_ETIMEDOUT	= 110,
	SYS_EINPROGRESS = 115,

	SYS_MAX_ERRNO = 4095,
} sys_errno;

typedef enum sys_open_flags : s32 {
	SYS_OPEN_READONLY  = 0x00000,
	SYS_OPEN_WRITEONLY = 0x00001,
	SYS_OPEN_READWRITE = 0x00002,
	SYS_OPEN_CREATE	   = 0x00040,
	SYS_OPEN_TRUNCATE  = 0x00200,
	SYS_OPEN_APPEND	   = 0x00400,
	SYS_OPEN_DIRECTORY = 0x10000,
	SYS_OPEN_CLOEXEC   = 0x80000,
} sys_open_flags;

typedef enum sys_open_mode : u16 {
	SYS_CREATE_OTHERS_EXEC	= 0x0001,
	SYS_CREATE_OTHERS_WRITE = 0x0002,
	SYS_CREATE_OTHERS_READ	= 0x0004,
	SYS_CREATE_GROUP_EXEC	= 0x0008,
	SYS_CREATE_GROUP_WRITE	= 0x0010,
	SYS_CREATE_GROUP_READ	= 0x0020,
	SYS_CREATE_USER_EXEC	= 0x0040,
	SYS_CREATE_USER_WRITE	= 0x0080,
	SYS_CREATE_USER_READ	= 0x0100,
} sys_open_mode;

typedef enum sys_stat_mode : u32 {
	SYS_STAT_MODE_FILE_TYPE_MASK	  = 0xF000,
	SYS_STAT_MODE_FILE_TYPE_FIFO	  = 0x1000,
	SYS_STAT_MODE_FILE_TYPE_CHARACTER = 0x2000,
	SYS_STAT_MODE_FILE_TYPE_DIRECTORY = 0x4000,
	SYS_STAT_MODE_FILE_TYPE_BLOCK	  = 0x6000,
	SYS_STAT_MODE_FILE_TYPE_REGULAR	  = 0x8000,
	SYS_STAT_MODE_FILE_TYPE_SYMLINK	  = 0xA000,
	SYS_STAT_MODE_FILE_TYPE_SOCKET	  = 0xC000,
} sys_stat_mode;

	#define SYS_STAT_MODE_IS_CHARACTER(Mode)     \
		(((Mode) & SYS_STAT_MODE_FILE_TYPE_MASK) \
		 == SYS_STAT_MODE_FILE_TYPE_CHARACTER)

	#define SYS_ADDRESS_FAMILY_UNIX 1

typedef enum sys_sock {
	SYS_SOCK_STREAM	  = 0x001,
	SYS_SOCK_NONBLOCK = 0x800,
} sys_sock;

typedef s32 sys_pid;
typedef u64 sys_dev;

typedef struct sys_sockaddr_unix {
	u16 Family;
	c08 Data[108];
} sys_sockaddr_unix;

typedef struct sys_sockaddr {
	u16 Family;
	union {
		c08	 MinData[14];
		char Data[];
	};
} sys_sockaddr;

typedef enum sys_msg_flags {
	SYS_MSG_PEEK		 = 0x0002,
	SYS_MSG_CTRUNC		 = 0x0008,
	SYS_MSG_TRUNC		 = 0x0020,
	SYS_MSG_DONTWAIT	 = 0x0040,
	SYS_MSG_NOSIGNAL	 = 0x4000,
	SYS_MSG_CMSG_CLOEXEC = 0x40000000,
} sys_msg_flags;

typedef struct sys_iovec {
	void *Base;
	usize Length;
} sys_iovec;

typedef struct sys_msghdr {
	vptr	   Name;
	usize	   NameSize;
	sys_iovec *IOVectors;
	usize	   IOVectorCount;
	vptr	   Control;
	usize	   ControlSize;
	s32		   Flags;
} sys_msghdr;

typedef enum sys_so {
	SYS_SO_ERROR = 4,
} sys_so;

typedef u32 sys_socklen;

typedef enum sys_sol {
	SYS_SOL_SOCKET = 1,
} sys_sol;

typedef enum sys_cmsg_type {
	SYS_SCM_RIGHTS		= 1,
	SYS_SCM_CREDENTIALS = 2,
	SYS_SCM_SECURITY	= 3,
	SYS_SCM_PIDFD		= 4,
} sys_cmsg_type;

	#define SYS_SCM_MAX_FD 253

typedef struct sys_cmsghdr {
	usize		  Length;
	sys_sol		  Level;
	sys_cmsg_type Type;
	usize		  Data[];
} sys_cmsghdr;

typedef union sys_cmsg {
	sys_cmsghdr Header;
	usize		Backing[256];
} sys_cmsg;

typedef enum sys_clock {
	SYS_CLOCK_REALTIME	= 0,
	SYS_CLOCK_MONOTONIC = 1,
} sys_clock;

typedef struct sys_timespec {
	u64 Seconds;
	u64 Nano;
} sys_timespec;

typedef enum sys_dt : u08 {
	SYS_DT_UNKNOWN	 = 0,
	SYS_DT_FIFO		 = 1,
	SYS_DT_CHARACTER = 2,
	SYS_DT_DIRECTORY = 4,
	SYS_DT_BLOCK	 = 6,
	SYS_DT_REGULAR	 = 8,
	SYS_DT_LINK		 = 10,
	SYS_DT_SOCKET	 = 12,
} sys_dt;

typedef struct sys_dirent64 {
	u64	   Inode;
	s64	   Off;
	u16	   EntrySize;
	sys_dt FileType;
	c08	   Name[];
} sys_dirent64;

	#define SYS_DEV_MAJOR(Dev)                                    \
		((((Dev) >> 8) & 0xFFF) | ((u32) ((Dev) >> 32) & ~0xFFF))
	#define SYS_DEV_MINOR(Dev) (((Dev) & 0xFF) | ((u32) ((Dev) >> 12) & ~0xFFu))

	#define SYS_DRM_FOURCC_CODE(A, B, C, D)                                    \
		((u32) (A) | ((u32) (B) << 8) | ((u32) (C) << 16) | ((u32) (D) << 24))

typedef enum sys_drm_format : u32 {
	DRM_FORMAT_XRGB8888	   = SYS_DRM_FOURCC_CODE('X', 'R', '2', '4'),
	DRM_FORMAT_XBGR8888	   = SYS_DRM_FOURCC_CODE('X', 'B', '2', '4'),
	DRM_FORMAT_ARGB8888	   = SYS_DRM_FOURCC_CODE('A', 'R', '2', '4'),
	DRM_FORMAT_RGBX1010102 = SYS_DRM_FOURCC_CODE('R', 'X', '3', '0'),
} sys_drm_format;

typedef enum sys_drm_format_modifier : u64 {
	DRM_FORMAT_MOD_LINEAR  = 0,
	DRM_FORMAT_MOD_INVALID = 0x00FFFFFFFFFFFFFFull,
} sys_drm_format_modifier;

	#define SYS_DRM_IOC_BASE	   'd'
	#define SYS_DRM_IOR(Id, Type)  SYS_IOR(SYS_DRM_IOC_BASE, Id, Type)
	#define SYS_DRM_IORW(Id, Type) SYS_IOWR(SYS_DRM_IOC_BASE, Id, Type)
	#define SYS_DRM_IOW(Id, Type)  SYS_IOW(SYS_DRM_IOC_BASE, Id, Type)

	#define SYS_DRM_IOCTL_GET_MAGIC SYS_DRM_IOR(0x02, u32)
	#define SYS_DRM_IOCTL_VERSION	SYS_DRM_IORW(0x00, sys_drm_version)

typedef enum sys_drm_node_type {
	SYS_DRM_TYPE_PRIMARY = 0,
	SYS_DRM_TYPE_CONTROL = 1,
	SYS_DRM_TYPE_RENDER	 = 2,
} sys_drm_node_type;

typedef struct sys_drm_version {
	s32			VersionMajor;
	s32			VersionMinor;
	s32			VersionPatchLevel;
	usize		NameLen;
	const char *Name;
	usize		DateLen;
	const char *Date;
	usize		DescLen;
	const char *Desc;
} sys_drm_version;

typedef enum sys_efd : s32 {
	SYS_EFD_SEMAPHORE = 0x00001,
	SYS_EFD_NONBLOCK  = 0x00800,
	SYS_EFD_CLOEXEC	  = 0x80000,
} sys_efd;

typedef enum sys_fcntl_op {
	SYS_F_DUPFD			= 0,
	SYS_F_DUPFD_CLOEXEC = 1030
} sys_fcntl_op;

	#define SYS_IOC_NONE	 0u
	#define SYS_IOC_WRITE	 1u
	#define SYS_IOC_READ	 2u
	#define SYS_IOC_SIZEBITS 14
	#define SYS_IOC(Mode, Base, Id, Size)    \
		(((Mode) << (16 + SYS_IOC_SIZEBITS)) \
		 | ((Size) << 16)                    \
		 | ((Base) << 8)                     \
		 | (Id))

	#define SYS_IOR(Base, Id, Type)                   \
		SYS_IOC(SYS_IOC_READ, Base, Id, sizeof(Type))
	#define SYS_IOW(Base, Id, Type)                    \
		SYS_IOC(SYS_IOC_WRITE, Base, Id, sizeof(Type))
	#define SYS_IOWR(Base, Id, Type)                                  \
		SYS_IOC(SYS_IOC_READ | SYS_IOC_WRITE, Base, Id, sizeof(Type))

typedef enum sys_mfd : s32 {
	SYS_MFD_CLOEXEC = 0x1,
} sys_mfd;

typedef enum sys_rtld : s32 {
	SYS_RTLD_LOCAL	  = 0x0000,
	SYS_RTLD_LAZY	  = 0x0001,
	SYS_RTLD_NOW	  = 0x0002,
	SYS_RTLD_NOLOAD	  = 0x0004,
	SYS_RTLD_DEEPBIND = 0x0008,
	SYS_RTLD_GLOBAL	  = 0x0100,
	SYS_RTLD_NODELETE = 0x1000,
} sys_rtld;

typedef enum sys_shut : s32 {
	SYS_SHUT_RD	  = 0,
	SYS_SHUT_WR	  = 1,
	SYS_SHUT_RDWR = 2,
} sys_shut;

typedef struct sys_stat {
	u64 DeviceId;
	u64 Inode;
	u64 Protection;

	sys_stat_mode Mode;
	u32			  UserID;
	u32			  GroupID;
	u32			  _Padding0;

	u64 SpecialDeviceId;
	s64 Size;
	s64 BlockSize;
	s64 BlockCount;

	sys_timespec LastAccess;
	sys_timespec LastContentChange;
	sys_timespec LastStatusChange;

	s64 _Padding1[3];
} sys_stat;

typedef enum sys_statx_mask_flags {
	SYS_STATX_MASK_TYPE			 = 0x00000001u,
	SYS_STATX_MASK_MODE			 = 0x00000002u,
	SYS_STATX_MASK_NLINK		 = 0x00000004u,
	SYS_STATX_MASK_UID			 = 0x00000008u,
	SYS_STATX_MASK_GID			 = 0x00000010u,
	SYS_STATX_MASK_ATIME		 = 0x00000020u,
	SYS_STATX_MASK_MTIME		 = 0x00000040u,
	SYS_STATX_MASK_CTIME		 = 0x00000080u,
	SYS_STATX_MASK_INO			 = 0x00000100u,
	SYS_STATX_MASK_SIZE			 = 0x00000200u,
	SYS_STATX_MASK_BLOCKS		 = 0x00000400u,
	SYS_STATX_MASK_BASIC_STATS	 = 0x000007FFu,
	SYS_STATX_MASK_BTIME		 = 0x00000800u,
	SYS_STATX_MASK_MNT_ID		 = 0x00001000u,
	SYS_STATX_MASK_DIOALIGN		 = 0x00002000u,
	SYS_STATX_MASK_MNT_ID_UNIQUE = 0x00004000u,
	SYS_STATX_MASK_SUBVOL		 = 0x00008000u,
	SYS_STATX_MASK_WRITE_ATOMIC	 = 0x00010000u,
} sys_statx_mask_flags;

typedef enum sys_statx_flags {
	SYS_STATX_FLAG_EMPTY_PATH = 0x1000
} sys_statx_flags;

typedef struct sys_statx_timestamp {
	s64 Seconds;
	u32 Nanoseconds;
	s32 _Padding0;
} sys_statx_timestamp;

typedef struct sys_statx {
	sys_statx_mask_flags Mask;

	u32 BlockSize;
	u64 Attributes;
	u32 HardLinkCount;
	u32 UserId;
	u32 GgroupId;
	u16 Mode;
	u16 _Padding0;

	u64 InodeId;
	u64 Size;
	u64 BlockCount;
	u64 AttributesMask;

	sys_statx_timestamp LastAccessTime;
	sys_statx_timestamp CreationTime;
	sys_statx_timestamp LastStatusChangeTime;
	sys_statx_timestamp LastWriteTime;

	u32 DevMajorId;
	u32 DevMinorId;

	u32 FilesystemDeviceMajorId;
	u32 FilesystemDeviceMinorId;

	u64 MountId;

	u32 DirectIoMemAlign;
	u32 DirectIoOffsetAlign;

	u64 SubvolumeId;

	u32 AtomicWriteUnitMin;
	u32 AtomicWriteUnitMax;
	u32 AtomicWriteSegmentsMax;

	u32 DirectIoReadOffsetAlign;

	u32 AtomicWriteUnitMaxOpt;
	u32 _Padding1;

	u64 _Padding2[9];
} sys_statx;

typedef ssize sys_time;
typedef ssize sys_suseconds;

typedef struct sys_timeval {
	sys_time	  Seconds;
	sys_suseconds Microseconds;
} sys_timeval;

typedef struct sys_rusage {
	sys_timeval UserTime;
	sys_timeval SystemTime;
	usize		MaxResidentSetSize;
	usize		IntegralSharedMemorySize;
	usize		IntegralUnsharedDataSize;
	usize		IntegralUnsharedStackSize;
	usize		PageReclaimCount;
	usize		PageFaultCount;
	usize		SwapCount;
	usize		BlockInputOperationCount;
	usize		BlockOutputOperationCount;
	usize		SentIPCMessageCount;
	usize		ReceivedIPCMessageCount;
	usize		ReceivedSignalCount;
	usize		VoluntaryContextSwitchCount;
	usize		InvoluntaryContextSwitchCount;
} sys_rusage;

typedef struct sys_pollfd {
	sys_fd Fd;
	s16	   Events;
	s16	   RetEvents;
} sys_pollfd;

typedef enum sys_poll_event {
	SYS_POLLIN	 = 0x01,
	SYS_POLLPRI	 = 0x02,
	SYS_POLLOUT	 = 0x04,
	SYS_POLLERR	 = 0x08,
	SYS_POLLHUP	 = 0x10,
	SYS_POLLNVAL = 0x20,
} sys_poll_event;

typedef enum sys_wait_options {
	SYS_WAIT_OPTION_NO_HANG	 = 1,
	SYS_WAIT_OPTION_UNTRACED = 2,
} sys_wait_options;

typedef enum sys_clone_flags {
	SYS_CLONE_VM			 = 0x00000100,
	SYS_CLONE_FS			 = 0x00000200,
	SYS_CLONE_FILES			 = 0x00000400,
	SYS_CLONE_SIGHAND		 = 0x00000800,
	SYS_CLONE_THREAD		 = 0x00010000,
	SYS_CLONE_SETTLS		 = 0x00080000,
	SYS_CLONE_PARENT_SETTID	 = 0x00100000,
	SYS_CLONE_CHILD_CLEARTID = 0x00200000,
	SYS_CLONE_IO			 = 0x80000000,
} sys_clone_flags;

typedef enum sys_futex_op {
	SYS_FUTEX_WAIT = 0,
	SYS_FUTEX_WAKE = 1,

	SYS_FUTEX_PRIVATE_FLAG = 0x80,
} sys_futex_op;

	#ifndef _USE_LOADER
typedef usize					sys_pthread;
typedef struct sys_pthread_attr sys_pthread_attr;
extern void *dlopen(const char *Path, sys_rtld Flags);
extern void *dlsym(void *Handle, const char *Symbol);
extern const char *dlerror(void);
extern s32 dlclose(void *Handle);
extern s32 pthread_create(
	sys_pthread * restrict Thread,
	const sys_pthread_attr * restrict Attr,
	void *(*StartRoutine)(void *),
	void * restrict Arg
);
extern s32 pthread_join(sys_pthread Thread, void **Retval);
	#endif

// clang-format off
#define LINUX_SYSCALLS \
	SYSCALL(0,   Read,         ssize,   u32 FileDescriptor, void *Buffer, u64 Count) \
	SYSCALL(1,   Write,        ssize,   u32 FileDescriptor, void *Buffer, u64 Count) \
	SYSCALL(2,   Open,         s32,     c08 *Filename, sys_open_flags Flags, sys_open_mode Mode) \
	SYSCALL(3,   Close,        s32,     u32 FileDescriptor) \
	SYSCALL(5,   FileStat,     s32,     u32 FileDescriptor, sys_stat *Stat) \
	SYSCALL(7,   Poll,         s32,     sys_pollfd *FileDescriptors, s32 FileDescriptorCount, s32 Timeout) \
	SYSCALL(8,   Seek,         ssize,   u32 FileDescriptor, ssize Offset, s32 Whence) \
	SYSCALL(9,   MMap,         void*,   void *Address, usize Length, sys_prot Protection, sys_map Flags, sys_fd Fd, s64 Offset) \
	SYSCALL(10,  MProtect,     s32,     void *Address, usize Length, sys_prot Protection) \
	SYSCALL(11,  MUnmap,       s32,     void *Address, usize Length) \
	SYSCALL(16,  IoCtl,        s32,     s32 FileDescriptor, usize Op, vptr Data) \
	SYSCALL(35,  NanoSleep,    s32,     sys_timespec *Duration, sys_timespec *Rem) \
	SYSCALL(41,  Socket,       s32,     s32 Domain, s32 Type, s32 Protocol) \
	SYSCALL(42,  Connect,      s32,     s32 SocketFileDescriptor, sys_sockaddr *Address, u32 AddressLength) \
	SYSCALL(44,  SendTo,       ssize,   s32 SocketFileDescriptor, vptr Buffer, usize Size, sys_msg_flags Flags, sys_sockaddr *Address, u32 AddressLength) \
	SYSCALL(46,  SendMsg,      ssize,   s32 SocketFileDescriptor, sys_msghdr *Message, sys_msg_flags Flags) \
	SYSCALL(47,  RecvMsg,      ssize,   s32 SocketFileDescriptor, sys_msghdr *Message, sys_msg_flags Flags) \
	SYSCALL(48,  Shutdown,     s32,     sys_fd Socket, sys_shut How) \
	SYSCALL(55,  GetSockOpt,   s32,     sys_fd Socket, sys_sol Level, sys_so Opt, void *OptValue, sys_socklen *OptLen) \
	SYSCALL(56,  Clone,        sys_pid, sys_clone_flags Flags, vptr Stack, s32 *ParentTidOut, s32 *ChildTidOut, usize TLS) \
	SYSCALL(57,  Fork,         sys_pid, void) \
	SYSCALL(60,  Exit,         void,    s32 ErrorCode) \
	SYSCALL(72,  Fcntl,        s32,     s32 FileDescriptor, sys_fcntl_op Op, ...) \
	SYSCALL(76,  Truncate,     s32,     c08 *Path, usize Length) \
	SYSCALL(77,  FTruncate,    s32,     s32 FileDescriptor, usize Length) \
	SYSCALL(79,  GetCwd,       s32,     c08 *Buffer, ssize Size) \
	SYSCALL(186, GetTid,       s32,     void) \
	SYSCALL(202, Futex,        s32,     atomic u32 *Value, sys_futex_op Op, u32 Target, sys_timespec *Time, u32 *Value2, u32 Target2) \
	SYSCALL(217, GetDirEnts64, ssize,   s32 Fd, sys_dirent64 *DirEntriesOut, u32 Count) \
	SYSCALL(228, GetClockTime, s32,     sys_clock Clock, sys_timespec *Timespec) \
	SYSCALL(231, ExitGroup,    s32,     s32 Status) \
	SYSCALL(290, EventFd2,     sys_fd,  s32 InitVal, sys_efd Flags) \
	SYSCALL(319, MemFdCreate,  sys_fd,  const c08 *Name, sys_mfd Flags) \
	SYSCALL(332, StatX,        s32,     s32 Fd, c08 *Path, sys_statx_flags Flags, sys_statx_mask_flags Mask, sys_statx *Stat)        \
		// clang-format on

	#define SYSCALL(Id, N, R, ...)                              \
		exported R __attribute__((naked)) Sys_##N(__VA_ARGS__);
LINUX_SYSCALLS
	#undef SYSCALL

#endif
