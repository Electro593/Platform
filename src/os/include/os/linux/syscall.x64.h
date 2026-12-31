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

/* clang-format off */
#define LINUX_SYSCALLS(X) \
	X(0,   Read,         ssize,   u32 FileDescriptor, void *Buffer, u64 Count) \
	X(1,   Write,        ssize,   u32 FileDescriptor, void *Buffer, u64 Count) \
	X(2,   Open,         s32,     c08 *Filename, linux_open_flags Flags, linux_open_mode Mode) \
	X(3,   Close,        s32,     u32 FileDescriptor) \
	X(5,   FileStat,     s32,     u32 FileDescriptor, linux_stat *Stat) \
	X(7,   Poll,         s32,     linux_pollfd *FileDescriptors, s32 FileDescriptorCount, s32 Timeout) \
	X(8,   Seek,         ssize,   u32 FileDescriptor, ssize Offset, s32 Whence) \
	X(9,   MMap,         void * nullable,	void * nullable Address, usize Length, linux_prot Protection, linux_map Flags, linux_fd Fd, s64 Offset) \
	X(10,  MProtect,     s32,				void * nonnull Address, usize Length, linux_prot Protection) \
	X(11,  MUnmap,       s32,				void * nullable Address, usize Length) \
	X(16,  IoCtl,        s32,     s32 FileDescriptor, usize Op, vptr Data) \
	X(35,  NanoSleep,    s32,     linux_timespec *Duration, linux_timespec *Rem) \
	X(41,  Socket,       s32,     s32 Domain, s32 Type, s32 Protocol) \
	X(42,  Connect,      s32,     s32 SocketFileDescriptor, linux_sockaddr *Address, u32 AddressLength) \
	X(44,  SendTo,       ssize,   s32 SocketFileDescriptor, vptr Buffer, usize Size, linux_msg_flags Flags, linux_sockaddr *Address, u32 AddressLength) \
	X(46,  SendMsg,      ssize,   s32 SocketFileDescriptor, linux_msghdr *Message, linux_msg_flags Flags) \
	X(47,  RecvMsg,      ssize,   s32 SocketFileDescriptor, linux_msghdr *Message, linux_msg_flags Flags) \
	X(48,  Shutdown,     s32,     linux_fd Socket, linux_shut How) \
	X(55,  GetSockOpt,   s32,     linux_fd Socket, linux_sol Level, linux_so Opt, void *OptValue, linux_socklen *OptLen) \
	X(56,  Clone,        linux_pid, linux_clone_flags Flags, vptr Stack, s32 *ParentTidOut, s32 *ChildTidOut, usize TLS) \
	X(57,  Fork,         linux_pid, void) \
	X(60,  Exit,         void,    s32 ErrorCode) \
	X(72,  Fcntl,        s32,     s32 FileDescriptor, linux_fcntl_op Op, ...) \
	X(76,  Truncate,     s32,     c08 *Path, usize Length) \
	X(77,  FTruncate,    s32,     s32 FileDescriptor, usize Length) \
	X(79,  GetCwd,       s32,     c08 *Buffer, ssize Size) \
	X(186, GetTid,       s32,     void) \
	X(202, Futex,        s32,     atomic u32 *Value, linux_futex_op Op, u32 Target, linux_timespec *Time, u32 *Value2, u32 Target2) \
	X(217, GetDirEnts64, ssize,   s32 Fd, linux_dirent64 *DirEntriesOut, u32 Count) \
	X(228, GetClockTime, s32,     linux_clock Clock, linux_timespec *Timespec) \
	X(231, ExitGroup,    s32,     s32 Status) \
	X(290, EventFd2,     linux_fd,  s32 InitVal, linux_efd Flags) \
	X(319, MemFdCreate,  linux_fd,  const c08 *Name, linux_mfd Flags) \
	X(332, StatX,        s32,     s32 Fd, c08 *Path, linux_statx_flags Flags, linux_statx_mask_flags Mask, linux_statx *Stat)
/* clang-format on */
