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
#include <util/memory.h>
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

typedef struct drm_device {
	sys_dev Dev;
	sys_fd	Fd;

	string Path;
} drm_device;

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

bool
DrmDevicesAreEqual(drm_device *A, drm_device *B)
{
	if (!A || !B) return A == B;
	return !String_Cmp(A->Path, B->Path);
}

static s32
OpenDrmDevice(string Name)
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

drm_device * nullable
OpenDrmRenderNodeFromDevice(heap * nonnull Heap, sys_dev Dev)
{
	Stack_Push();

	u32 Major = SYS_DEV_MAJOR(Dev);
	u32 Minor = SYS_DEV_MINOR(Dev);

	string PathName = FNStringL("/sys/dev/char/%d:%d/device/drm", Major, Minor);
	sys_fd PathFd	= Sys_Open(
		PathName.Text,
		SYS_OPEN_READONLY | SYS_OPEN_DIRECTORY | SYS_OPEN_CLOEXEC,
		0
	);
	if (PathFd < 0) return nullptr;

	sys_dirent64		   DirEntries[16];
	sys_dirent64 * nonnull Entry;
	while (true) {
		ssize Result = Sys_GetDirEnts64(PathFd, DirEntries, sizeof(DirEntries));
		if (Result <= 0) break;

		Entry = DirEntries;
		while (Result > 0) {
			string EntryName = CString(Entry->Name);
			if (String_BeginsWith(EntryName, CStringL("renderD"))) {
				string Path = FNStringL("/dev/dri/%s", EntryName);
				sys_fd Fd	= OpenDrmDevice(Path);
				if (Fd >= 0) {
					Sys_Close(PathFd);
					drm_device *Device =
						Heap_AllocateA(Heap, sizeof(drm_device));
					*Device = (drm_device){Dev, Fd, HString(Heap, PathName)};
					Stack_Pop();
					return Device;
				}
			}

			Result -= Entry->EntrySize;
			Entry	= (void *) ((usize) Entry + Entry->EntrySize);
		}
	}

	Sys_Close(PathFd);
	return nullptr;
}

void
CloseDrmDevice(drm_device * nullable Device)
{
	if (!Device) return;
	Sys_Close(Device->Fd);
	Heap_FreeA(Device->Path.Text);
}
