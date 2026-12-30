/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

// IWYU pragma: private, include <os/linux.h>
#pragma once

#include <shared.h>

typedef s32 linux_fd;

#define LINUX_STDIN_FILENO	(linux_fd)(0)
#define LINUX_STDOUT_FILENO (linux_fd)(1)
#define LINUX_STDERR_FILENO (linux_fd)(2)

typedef enum linux_prot {
	LINUX_PROT_NONE	 = 0x0,
	LINUX_PROT_READ	 = 0x1,
	LINUX_PROT_WRITE = 0x2,
	LINUX_PROT_EXEC	 = 0x4,
} linux_prot;

#define LINUX_SEEK_BEGINNING 0
#define LINUX_SEEK_CURRENT	 1
#define LINUX_SEEK_END		 2

typedef enum linux_map {
	LINUX_MAP_SHARED		= 0x0000001,
	LINUX_MAP_PRIVATE		= 0x0000002,
	LINUX_MAP_FIXED			= 0x0000010,
	LINUX_MAP_ANONYMOUS		= 0x0000020,
	LINUX_MAP_32BIT			= 0x0000040,
	LINUX_MAP_GROWSDOWN		= 0x0000100,
	LINUX_MAP_DENYWRITE		= 0x0000800,
	LINUX_MAP_EXECUTABLE	= 0x0001000,
	LINUX_MAP_LOCKED		= 0x0002000,
	LINUX_MAP_NORESERVE		= 0x0004000,
	LINUX_MAP_POPULATE		= 0x0008000,
	LINUX_MAP_NONBLOCK		= 0x0010000,
	LINUX_MAP_STACK			= 0x0020000,
	LINUX_MAP_UNINITIALIZED = 0x4000000,
} linux_map;

typedef enum linux_errno {
	LINUX_EPERM	  = 1,	/* Operation not permitted */
	LINUX_ENOENT  = 2,	/* No such file or directory */
	LINUX_ESRCH	  = 3,	/* No such process */
	LINUX_EINTR	  = 4,	/* Interrupted system call */
	LINUX_EIO	  = 5,	/* I/O error */
	LINUX_ENXIO	  = 6,	/* No such device or address */
	LINUX_E2BIG	  = 7,	/* Argument list too long */
	LINUX_ENOEXEC = 8,	/* Exec format error */
	LINUX_EBADF	  = 9,	/* Bad file number */
	LINUX_ECHILD  = 10, /* No child processes */
	LINUX_EAGAIN  = 11, /* Try again */
	LINUX_ENOMEM  = 12, /* Out of memory */
	LINUX_EACCES  = 13, /* Permission denied */
	LINUX_EFAULT  = 14, /* Bad address */
	LINUX_ENOTBLK = 15, /* Block device required */
	LINUX_EBUSY	  = 16, /* Device or resource busy */
	LINUX_EEXIST  = 17, /* File exists */
	LINUX_EXDEV	  = 18, /* Cross-device link */
	LINUX_ENODEV  = 19, /* No such device */
	LINUX_ENOTDIR = 20, /* Not a directory */
	LINUX_EISDIR  = 21, /* Is a directory */
	LINUX_EINVAL  = 22, /* Invalid argument */
	LINUX_ENFILE  = 23, /* File table overflow */
	LINUX_EMFILE  = 24, /* Too many open files */
	LINUX_ENOTTY  = 25, /* Not a typewriter */
	LINUX_ETXTBSY = 26, /* Text file busy */
	LINUX_EFBIG	  = 27, /* File too large */
	LINUX_ENOSPC  = 28, /* No space left on device */
	LINUX_ESPIPE  = 29, /* Illegal seek */
	LINUX_EROFS	  = 30, /* Read-only file system */
	LINUX_EMLINK  = 31, /* Too many links */
	LINUX_EPIPE	  = 32, /* Broken pipe */
	LINUX_EDOM	  = 33, /* Math argument out of domain of func */
	LINUX_ERANGE  = 34, /* Math result not representable */

	LINUX_EDEADLK	   = 35, /* Resource deadlock would occur */
	LINUX_ENAMETOOLONG = 36, /* File name too long */
	LINUX_ENOLCK	   = 37, /* No record locks available */
	LINUX_ENOSYS	   = 38, /* Invalid system call number */

	LINUX_ECONNRESET  = 104,
	LINUX_ETIMEDOUT	  = 110,
	LINUX_EINPROGRESS = 115,

	LINUX_MAX_ERRNO = 4095,
} linux_errno;

typedef enum linux_open_flags : s32 {
	LINUX_OPEN_READONLY	 = 0x00000,
	LINUX_OPEN_WRITEONLY = 0x00001,
	LINUX_OPEN_READWRITE = 0x00002,
	LINUX_OPEN_CREATE	 = 0x00040,
	LINUX_OPEN_TRUNCATE	 = 0x00200,
	LINUX_OPEN_APPEND	 = 0x00400,
	LINUX_OPEN_DIRECTORY = 0x10000,
	LINUX_OPEN_CLOEXEC	 = 0x80000,
} linux_open_flags;

typedef enum linux_open_mode : u16 {
	LINUX_CREATE_OTHERS_EXEC  = 0x0001,
	LINUX_CREATE_OTHERS_WRITE = 0x0002,
	LINUX_CREATE_OTHERS_READ  = 0x0004,
	LINUX_CREATE_GROUP_EXEC	  = 0x0008,
	LINUX_CREATE_GROUP_WRITE  = 0x0010,
	LINUX_CREATE_GROUP_READ	  = 0x0020,
	LINUX_CREATE_USER_EXEC	  = 0x0040,
	LINUX_CREATE_USER_WRITE	  = 0x0080,
	LINUX_CREATE_USER_READ	  = 0x0100,
} linux_open_mode;

typedef enum linux_stat_mode : u32 {
	LINUX_STAT_MODE_FILE_TYPE_MASK		= 0xF000,
	LINUX_STAT_MODE_FILE_TYPE_FIFO		= 0x1000,
	LINUX_STAT_MODE_FILE_TYPE_CHARACTER = 0x2000,
	LINUX_STAT_MODE_FILE_TYPE_DIRECTORY = 0x4000,
	LINUX_STAT_MODE_FILE_TYPE_BLOCK		= 0x6000,
	LINUX_STAT_MODE_FILE_TYPE_REGULAR	= 0x8000,
	LINUX_STAT_MODE_FILE_TYPE_SYMLINK	= 0xA000,
	LINUX_STAT_MODE_FILE_TYPE_SOCKET	= 0xC000,
} linux_stat_mode;

#define LINUX_STAT_MODE_IS_CHARACTER(Mode)     \
	(((Mode) & LINUX_STAT_MODE_FILE_TYPE_MASK) \
	 == LINUX_STAT_MODE_FILE_TYPE_CHARACTER)

#define LINUX_ADDRESS_FAMILY_UNIX 1

typedef enum linux_sock {
	LINUX_SOCK_STREAM	= 0x001,
	LINUX_SOCK_NONBLOCK = 0x800,
} linux_sock;

typedef s32 linux_pid;
typedef u64 linux_dev;

typedef struct linux_sockaddr_unix {
	u16 Family;
	c08 Data[108];
} linux_sockaddr_unix;

typedef struct linux_sockaddr {
	u16 Family;
	union {
		c08	 MinData[14];
		char Data[];
	};
} linux_sockaddr;

typedef enum linux_msg_flags {
	LINUX_MSG_PEEK		   = 0x0002,
	LINUX_MSG_CTRUNC	   = 0x0008,
	LINUX_MSG_TRUNC		   = 0x0020,
	LINUX_MSG_DONTWAIT	   = 0x0040,
	LINUX_MSG_NOSIGNAL	   = 0x4000,
	LINUX_MSG_CMSG_CLOEXEC = 0x40000000,
} linux_msg_flags;

typedef struct linux_iovec {
	void *Base;
	usize Length;
} linux_iovec;

typedef struct linux_msghdr {
	vptr		 Name;
	usize		 NameSize;
	linux_iovec *IOVectors;
	usize		 IOVectorCount;
	vptr		 Control;
	usize		 ControlSize;
	s32			 Flags;
} linux_msghdr;

typedef enum linux_so {
	LINUX_SO_ERROR = 4,
} linux_so;

typedef u32 linux_socklen;

typedef enum linux_sol {
	LINUX_SOL_SOCKET = 1,
} linux_sol;

typedef enum linux_cmsg_type {
	LINUX_SCM_RIGHTS	  = 1,
	LINUX_SCM_CREDENTIALS = 2,
	LINUX_SCM_SECURITY	  = 3,
	LINUX_SCM_PIDFD		  = 4,
} linux_cmsg_type;

#define LINUX_SCM_MAX_FD 253

typedef struct linux_cmsghdr {
	usize			Length;
	linux_sol		Level;
	linux_cmsg_type Type;
	usize			Data[];
} linux_cmsghdr;

typedef union linux_cmsg {
	linux_cmsghdr Header;
	usize		  Backing[256];
} linux_cmsg;

typedef enum linux_clock {
	LINUX_CLOCK_REALTIME  = 0,
	LINUX_CLOCK_MONOTONIC = 1,
} linux_clock;

typedef struct linux_timespec {
	u64 Seconds;
	u64 Nano;
} linux_timespec;

typedef enum linux_dt : u08 {
	LINUX_DT_UNKNOWN   = 0,
	LINUX_DT_FIFO	   = 1,
	LINUX_DT_CHARACTER = 2,
	LINUX_DT_DIRECTORY = 4,
	LINUX_DT_BLOCK	   = 6,
	LINUX_DT_REGULAR   = 8,
	LINUX_DT_LINK	   = 10,
	LINUX_DT_SOCKET	   = 12,
} linux_dt;

typedef struct linux_dirent64 {
	u64		 Inode;
	s64		 Off;
	u16		 EntrySize;
	linux_dt FileType;
	c08		 Name[];
} linux_dirent64;

#define LINUX_DEV_MAJOR(Dev)                                  \
	((((Dev) >> 8) & 0xFFF) | ((u32) ((Dev) >> 32) & ~0xFFF))
#define LINUX_DEV_MINOR(Dev) (((Dev) & 0xFF) | ((u32) ((Dev) >> 12) & ~0xFFu))

#define LINUX_DRM_FOURCC_CODE(A, B, C, D)                                  \
	((u32) (A) | ((u32) (B) << 8) | ((u32) (C) << 16) | ((u32) (D) << 24))

typedef enum linux_drm_format : u32 {
	DRM_FORMAT_XRGB8888	   = LINUX_DRM_FOURCC_CODE('X', 'R', '2', '4'),
	DRM_FORMAT_XBGR8888	   = LINUX_DRM_FOURCC_CODE('X', 'B', '2', '4'),
	DRM_FORMAT_ARGB8888	   = LINUX_DRM_FOURCC_CODE('A', 'R', '2', '4'),
	DRM_FORMAT_RGBX1010102 = LINUX_DRM_FOURCC_CODE('R', 'X', '3', '0'),
} linux_drm_format;

typedef enum linux_drm_format_modifier : u64 {
	DRM_FORMAT_MOD_LINEAR  = 0,
	DRM_FORMAT_MOD_INVALID = 0x00FFFFFFFFFFFFFFull,
} linux_drm_format_modifier;

#define LINUX_DRM_IOC_BASE		 'd'
#define LINUX_DRM_IOR(Id, Type)	 LINUX_IOR(LINUX_DRM_IOC_BASE, Id, Type)
#define LINUX_DRM_IORW(Id, Type) LINUX_IOWR(LINUX_DRM_IOC_BASE, Id, Type)
#define LINUX_DRM_IOW(Id, Type)	 LINUX_IOW(LINUX_DRM_IOC_BASE, Id, Type)

#define LINUX_DRM_IOCTL_GET_MAGIC LINUX_DRM_IOR(0x02, u32)
#define LINUX_DRM_IOCTL_VERSION	  LINUX_DRM_IORW(0x00, linux_drm_version)

typedef enum linux_drm_node_type {
	LINUX_DRM_TYPE_PRIMARY = 0,
	LINUX_DRM_TYPE_CONTROL = 1,
	LINUX_DRM_TYPE_RENDER  = 2,
} linux_drm_node_type;

typedef struct linux_drm_version {
	s32			VersionMajor;
	s32			VersionMinor;
	s32			VersionPatchLevel;
	usize		NameLen;
	const char *Name;
	usize		DateLen;
	const char *Date;
	usize		DescLen;
	const char *Desc;
} linux_drm_version;

typedef enum linux_efd : s32 {
	LINUX_EFD_SEMAPHORE = 0x00001,
	LINUX_EFD_NONBLOCK	= 0x00800,
	LINUX_EFD_CLOEXEC	= 0x80000,
} linux_efd;

typedef enum linux_fcntl_op {
	LINUX_F_DUPFD		  = 0,
	LINUX_F_DUPFD_CLOEXEC = 1030
} linux_fcntl_op;

#define LINUX_IOC_NONE	   0u
#define LINUX_IOC_WRITE	   1u
#define LINUX_IOC_READ	   2u
#define LINUX_IOC_SIZEBITS 14
#define LINUX_IOC(Mode, Base, Id, Size)    \
	(((Mode) << (16 + LINUX_IOC_SIZEBITS)) \
	 | ((Size) << 16)                      \
	 | ((Base) << 8)                       \
	 | (Id))

#define LINUX_IOR(Base, Id, Type)                     \
	LINUX_IOC(LINUX_IOC_READ, Base, Id, sizeof(Type))
#define LINUX_IOW(Base, Id, Type)                      \
	LINUX_IOC(LINUX_IOC_WRITE, Base, Id, sizeof(Type))
#define LINUX_IOWR(Base, Id, Type)                                      \
	LINUX_IOC(LINUX_IOC_READ | LINUX_IOC_WRITE, Base, Id, sizeof(Type))

typedef enum linux_mfd : s32 {
	LINUX_MFD_CLOEXEC = 0x1,
} linux_mfd;

typedef enum linux_rtld : s32 {
	LINUX_RTLD_LOCAL	= 0x0000,
	LINUX_RTLD_LAZY		= 0x0001,
	LINUX_RTLD_NOW		= 0x0002,
	LINUX_RTLD_NOLOAD	= 0x0004,
	LINUX_RTLD_DEEPBIND = 0x0008,
	LINUX_RTLD_GLOBAL	= 0x0100,
	LINUX_RTLD_NODELETE = 0x1000,
} linux_rtld;

typedef enum linux_shut : s32 {
	LINUX_SHUT_RD	= 0,
	LINUX_SHUT_WR	= 1,
	LINUX_SHUT_RDWR = 2,
} linux_shut;

typedef struct linux_stat {
	u64 DeviceId;
	u64 Inode;
	u64 Protection;

	linux_stat_mode Mode;
	u32				UserID;
	u32				GroupID;
	u32				_Padding0;

	u64 SpecialDeviceId;
	s64 Size;
	s64 BlockSize;
	s64 BlockCount;

	linux_timespec LastAccess;
	linux_timespec LastContentChange;
	linux_timespec LastStatusChange;

	s64 _Padding1[3];
} linux_stat;

typedef enum linux_statx_mask_flags {
	LINUX_STATX_MASK_TYPE		   = 0x00000001u,
	LINUX_STATX_MASK_MODE		   = 0x00000002u,
	LINUX_STATX_MASK_NLINK		   = 0x00000004u,
	LINUX_STATX_MASK_UID		   = 0x00000008u,
	LINUX_STATX_MASK_GID		   = 0x00000010u,
	LINUX_STATX_MASK_ATIME		   = 0x00000020u,
	LINUX_STATX_MASK_MTIME		   = 0x00000040u,
	LINUX_STATX_MASK_CTIME		   = 0x00000080u,
	LINUX_STATX_MASK_INO		   = 0x00000100u,
	LINUX_STATX_MASK_SIZE		   = 0x00000200u,
	LINUX_STATX_MASK_BLOCKS		   = 0x00000400u,
	LINUX_STATX_MASK_BASIC_STATS   = 0x000007FFu,
	LINUX_STATX_MASK_BTIME		   = 0x00000800u,
	LINUX_STATX_MASK_MNT_ID		   = 0x00001000u,
	LINUX_STATX_MASK_DIOALIGN	   = 0x00002000u,
	LINUX_STATX_MASK_MNT_ID_UNIQUE = 0x00004000u,
	LINUX_STATX_MASK_SUBVOL		   = 0x00008000u,
	LINUX_STATX_MASK_WRITE_ATOMIC  = 0x00010000u,
} linux_statx_mask_flags;

typedef enum linux_statx_flags {
	LINUX_STATX_FLAG_EMPTY_PATH = 0x1000
} linux_statx_flags;

typedef struct linux_statx_timestamp {
	s64 Seconds;
	u32 Nanoseconds;
	s32 _Padding0;
} linux_statx_timestamp;

typedef struct linux_statx {
	linux_statx_mask_flags Mask;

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

	linux_statx_timestamp LastAccessTime;
	linux_statx_timestamp CreationTime;
	linux_statx_timestamp LastStatusChangeTime;
	linux_statx_timestamp LastWriteTime;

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
} linux_statx;

typedef ssize linux_time;
typedef ssize linux_suseconds;

typedef struct linux_timeval {
	linux_time		Seconds;
	linux_suseconds Microseconds;
} linux_timeval;

typedef struct linux_rusage {
	linux_timeval UserTime;
	linux_timeval SystemTime;
	usize		  MaxResidentSetSize;
	usize		  IntegralSharedMemorySize;
	usize		  IntegralUnsharedDataSize;
	usize		  IntegralUnsharedStackSize;
	usize		  PageReclaimCount;
	usize		  PageFaultCount;
	usize		  SwapCount;
	usize		  BlockInputOperationCount;
	usize		  BlockOutputOperationCount;
	usize		  SentIPCMessageCount;
	usize		  ReceivedIPCMessageCount;
	usize		  ReceivedSignalCount;
	usize		  VoluntaryContextSwitchCount;
	usize		  InvoluntaryContextSwitchCount;
} linux_rusage;

typedef struct linux_pollfd {
	linux_fd Fd;
	s16		 Events;
	s16		 RetEvents;
} linux_pollfd;

typedef enum linux_poll_event {
	LINUX_POLLIN   = 0x01,
	LINUX_POLLPRI  = 0x02,
	LINUX_POLLOUT  = 0x04,
	LINUX_POLLERR  = 0x08,
	LINUX_POLLHUP  = 0x10,
	LINUX_POLLNVAL = 0x20,
} linux_poll_event;

typedef enum linux_wait_options {
	LINUX_WAIT_OPTION_NO_HANG  = 1,
	LINUX_WAIT_OPTION_UNTRACED = 2,
} linux_wait_options;

typedef enum linux_clone_flags {
	LINUX_CLONE_VM			   = 0x00000100,
	LINUX_CLONE_FS			   = 0x00000200,
	LINUX_CLONE_FILES		   = 0x00000400,
	LINUX_CLONE_SIGHAND		   = 0x00000800,
	LINUX_CLONE_THREAD		   = 0x00010000,
	LINUX_CLONE_SETTLS		   = 0x00080000,
	LINUX_CLONE_PARENT_SETTID  = 0x00100000,
	LINUX_CLONE_CHILD_CLEARTID = 0x00200000,
	LINUX_CLONE_IO			   = 0x80000000,
} linux_clone_flags;

typedef enum linux_futex_op {
	LINUX_FUTEX_WAIT = 0,
	LINUX_FUTEX_WAKE = 1,

	LINUX_FUTEX_PRIVATE_FLAG = 0x80,
} linux_futex_op;
