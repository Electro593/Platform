/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <platform/linux.h>
#include <platform/linux/drm.h>
#include <shared.h>
#include <util/string.h>

#define DRM_DEV_MAJOR 226

#define DRM_IOC_READ	 2u
#define DRM_IOC_SIZEBITS 14

#define DRM_IOC(MODE, BASE, ID, SIZE)                                     \
	((MODE << (16 + DRM_IOC_SIZEBITS)) | (SIZE << 16) | (BASE << 8) | ID)

#define DRM_IOR(ID, TYPE)                                   \
	DRM_IOC(DRM_IOC_READ, DRM_IOCTL_BASE, ID, sizeof(TYPE))

#define DRM_IOCTL_BASE		'd'
#define DRM_IOCTL_GET_MAGIC DRM_IOR(0x02, u32)

static s32
DrmIoCtl(sys_fd Fd, usize Op, void * nonnull Data)
{
	s32 Result;
	do {
		Result = Sys_IoCtl(Fd, Op, Data);
	} while (Result == -SYS_EINTR || Result == -SYS_EAGAIN);

	return Result;
}

s32
GetDrmMagicNumber(sys_fd Fd, u32 * nonnull MagicOut)
{ return DrmIoCtl(Fd, DRM_IOCTL_GET_MAGIC, MagicOut); }

drm_node_type
GetDrmNodeType(sys_fd Fd)
{
	sys_stat Stat;
	s32		 Result = Sys_FileStat(Fd, &Stat);
	if (Result < 0) return Result;

	s32 Major = SYS_DEV_MAJOR(Stat.SpecialDeviceId);
	s32 Minor = SYS_DEV_MINOR(Stat.SpecialDeviceId);

	if (Major != DRM_DEV_MAJOR) return -SYS_EINVAL;

	drm_node_type NodeType = Minor >> 6;
	if (NodeType >= 0 && NodeType < DRM_NODE_TYPE_COUNT) return NodeType;

	return -SYS_ENODEV;
}

sys_fd
OpenDrmDriver(string Name)
{
	sys_fd Fd = Sys_Open(Name.Text, SYS_OPEN_READWRITE | SYS_OPEN_CLOEXEC, 0);
	if (Fd < 0) return Fd;

	sys_stat Stat;
	s32		 Result = Sys_FileStat(Fd, &Stat);
	if (Result < 0 || !SYS_STAT_MODE_IS_CHARACTER(Stat.Mode)) {
		Sys_Close(Fd);
		return -SYS_ENODEV;
	}

	return Fd;
}

s32
CloseDrmDriver(sys_fd Fd)
{ return Sys_Close(Fd); }

s32
OpenDrmRenderNodeFromDevice(sys_dev DeviceId)
{
	u32 Major = SYS_DEV_MAJOR(DeviceId);
	u32 Minor = SYS_DEV_MINOR(DeviceId);

	string PathName = FNStringL("/sys/dev/char/%d:%d/device/drm", Major, Minor);
	sys_fd PathFd	= Sys_Open(
		PathName.Text,
		SYS_OPEN_READONLY | SYS_OPEN_DIRECTORY | SYS_OPEN_CLOEXEC,
		0
	);
	if (PathFd < 0) return PathFd;
	ssize FdResult = 0;

	sys_dirent64		   DirEntries[16];
	sys_dirent64 * nonnull Entry;
	while (true) {
		FdResult = Sys_GetDirEnts64(PathFd, DirEntries, sizeof(DirEntries));
		if (FdResult < 0) break;
		if (FdResult == 0) {
			FdResult = -SYS_ENODEV;
			break;
		}

		Entry = DirEntries;
		while (FdResult > 0) {
			string EntryName = CString(Entry->Name);
			if (String_BeginsWith(EntryName, CStringL("renderD"))) {
				string Path		= FNStringL("/dev/dri/%s", EntryName);
				sys_fd DriverFd = OpenDrmDriver(Path);
				if (DriverFd >= 0) {
					Sys_Close(PathFd);
					return DriverFd;
				}
			}

			FdResult -= Entry->EntrySize;
			Entry	  = (void *) ((usize) Entry + Entry->EntrySize);
		}
	}

	Sys_Close(PathFd);
	return FdResult;
}
