/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <os/linux.h>
#include <platform/linux/drm.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>

static s32
DrmIoCtl(linux_fd Fd, usize Op, void * nonnull Data)
{
	s32 Result;
	do {
		Result = LinuxIoCtl(Fd, Op, Data);
	} while (Result == -LINUX_EINTR || Result == -LINUX_EAGAIN);
	return Result;
}

bool
DrmDevicesAreEqual(drm_node *A, drm_node *B)
{
	if (!A || !B) return A == B;
	return A->GpuStat.Inode == B->GpuStat.Inode;
}

linux_drm_node_type
DrmNodeType(drm_node * nonnull Device)
{ return LINUX_DEV_MINOR(Device->Stat.SpecialDeviceId) >> 6; }

drm_node_iterator * nullable
IterateDrmNodes(heap * nonnull Heap, const linux_dev * nullable Dev)
{
	Stack_Push();
	string DirName = STR("/dev/dri\0");
	if (Dev)
		DirName = FNStringL(
			"/sys/dev/char/%d:%d/device/drm\0",
			LINUX_DEV_MAJOR(*Dev),
			LINUX_DEV_MINOR(*Dev)
		);

	linux_fd DirFd = LinuxOpen(
		DirName.Text,
		LINUX_OPEN_READONLY | LINUX_OPEN_DIRECTORY | LINUX_OPEN_CLOEXEC,
		0
	);
	Stack_Pop();
	if (DirFd < 0) return nullptr;

	drm_node_iterator *Iterator =
		Heap_AllocateA(Heap, sizeof(drm_node_iterator));
	*Iterator = (drm_node_iterator){.Heap = Heap, .DirFd = DirFd};

	return Iterator;
}

void
FreeDrmNodeIterator(drm_node_iterator * nullable Iter)
{
	if (!Iter) return;
	LinuxClose(Iter->DirFd);
	Heap_FreeA(Iter);
}

drm_node * nullable
NextDrmNode(drm_node_iterator * nullable Iter)
{
	if (!Iter) return nullptr;
	while (true) {
		if (Iter->Offset + sizeof(linux_dirent64) > Iter->Size) {
			Iter->Size -= Iter->Offset;
			Mem_Cpy(
				Iter->DirEntries,
				Iter->DirEntries + Iter->Offset,
				Iter->Size
			);
			Iter->Offset = 0;

			ssize Result = LinuxGetDirEnts64(
				Iter->DirFd,
				(void *) (Iter->DirEntries + Iter->Size),
				sizeof(Iter->DirEntries) - Iter->Size
			);
			if (Result < 0) return nullptr;
			Iter->Size += Result;
			if (Iter->Size < sizeof(linux_dirent64)) return nullptr;
		}

		linux_dirent64 *Entry  = (void *) (Iter->DirEntries + Iter->Offset);
		Iter->Offset		  += Entry->EntrySize;
		if (Entry->FileType != LINUX_DT_DIRECTORY
			&& Entry->FileType != LINUX_DT_CHARACTER)
			continue;

		string Name = CString(Entry->Name);
		if (!String_Cmp(Name, STR(".")) || !String_Cmp(Name, STR("..")))
			continue;

		Stack_Push();
		linux_fd Fd = LinuxOpen(
			FStringL("/dev/dri/%s\0", Name).Text,
			LINUX_OPEN_READWRITE | LINUX_OPEN_CLOEXEC,
			0
		);
		Stack_Pop();
		if (Fd < 0) continue;

		linux_stat Stat;
		s32		   Result = LinuxFileStat(Fd, &Stat);
		if (Result < 0 || !LINUX_STAT_MODE_IS_CHARACTER(Stat.Mode)) {
			LinuxClose(Fd);
			continue;
		}

		linux_drm_version Version = {};

		Result = DrmIoCtl(Fd, LINUX_DRM_IOCTL_VERSION, &Version);
		if (Result < 0) {
			LinuxClose(Fd);
			continue;
		}

		Stack_Push();
		string GpuPath = FStringL(
			"/sys/dev/char/%d:%d/device\0",
			LINUX_DEV_MAJOR(Stat.SpecialDeviceId),
			LINUX_DEV_MINOR(Stat.SpecialDeviceId)
		);
		linux_fd GpuFd = LinuxOpen(
			GpuPath.Text,
			LINUX_OPEN_READONLY | LINUX_OPEN_DIRECTORY | LINUX_OPEN_CLOEXEC,
			0
		);
		Stack_Pop();
		if (GpuFd < 0) {
			LinuxClose(Fd);
			continue;
		}

		linux_stat GpuStat;
		Result = LinuxFileStat(GpuFd, &GpuStat);
		LinuxClose(GpuFd);
		if (Result < 0) {
			LinuxClose(Fd);
			continue;
		}

		drm_node *Device = Heap_AllocateA(Iter->Heap, sizeof(drm_node));
		*Device			 = (drm_node){Fd, Stat, GpuStat};
		return Device;
	}
}

void
FreeDrmNode(drm_node * nullable Device)
{
	if (!Device) return;
	LinuxClose(Device->Fd);
	Heap_FreeA(Device);
}

drm_node * nullable
OpenDrmRenderNodeFromDevice(heap * nonnull Heap, linux_dev Dev)
{
	drm_node		  *Node;
	drm_node_iterator *Iter = IterateDrmNodes(Heap, &Dev);
	while ((Node = NextDrmNode(Iter))) {
		linux_drm_node_type Type = DrmNodeType(Node);
		if (Type == LINUX_DRM_TYPE_RENDER) break;
		FreeDrmNode(Node);
	}
	FreeDrmNodeIterator(Iter);
	return Node;
}
