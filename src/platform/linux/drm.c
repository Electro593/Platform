/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <platform/linux.h>
#include <platform/linux/drm.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>

static s32
DrmIoCtl(sys_fd Fd, usize Op, void * nonnull Data)
{
	s32 Result;
	do {
		Result = Sys_IoCtl(Fd, Op, Data);
	} while (Result == -SYS_EINTR || Result == -SYS_EAGAIN);
	return Result;
}

bool
DrmDevicesAreEqual(drm_node *A, drm_node *B)
{
	if (!A || !B) return A == B;
	return A->GpuStat.Inode == B->GpuStat.Inode;
}

sys_drm_node_type
DrmNodeType(drm_node * nonnull Device)
{ return SYS_DEV_MINOR(Device->Stat.SpecialDeviceId) >> 6; }

drm_node_iterator * nullable
IterateDrmNodes(heap * nonnull Heap, const sys_dev * nullable Dev)
{
	Stack_Push();
	string DirName = STR("/dev/dri\0");
	if (Dev)
		DirName = FNStringL(
			"/sys/dev/char/%d:%d/device/drm\0",
			SYS_DEV_MAJOR(*Dev),
			SYS_DEV_MINOR(*Dev)
		);

	sys_fd DirFd = Sys_Open(
		DirName.Text,
		SYS_OPEN_READONLY | SYS_OPEN_DIRECTORY | SYS_OPEN_CLOEXEC,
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
	Sys_Close(Iter->DirFd);
	Heap_FreeA(Iter);
}

drm_node * nullable
NextDrmNode(drm_node_iterator * nullable Iter)
{
	if (!Iter) return nullptr;
	while (true) {
		if (Iter->Offset + sizeof(sys_dirent64) > Iter->Size) {
			Iter->Size -= Iter->Offset;
			Mem_Cpy(
				Iter->DirEntries,
				Iter->DirEntries + Iter->Offset,
				Iter->Size
			);
			Iter->Offset = 0;

			ssize Result = Sys_GetDirEnts64(
				Iter->DirFd,
				(void *) (Iter->DirEntries + Iter->Size),
				sizeof(Iter->DirEntries) - Iter->Size
			);
			if (Result < 0) return nullptr;
			Iter->Size += Result;
			if (Iter->Size < sizeof(sys_dirent64)) return nullptr;
		}

		sys_dirent64 *Entry	 = (void *) (Iter->DirEntries + Iter->Offset);
		Iter->Offset		+= Entry->EntrySize;
		if (Entry->FileType != SYS_DT_DIRECTORY
			&& Entry->FileType != SYS_DT_CHARACTER)
			continue;

		string Name = CString(Entry->Name);
		if (!String_Cmp(Name, STR(".")) || !String_Cmp(Name, STR("..")))
			continue;

		Stack_Push();
		sys_fd Fd = Sys_Open(
			FStringL("/dev/dri/%s\0", Name).Text,
			SYS_OPEN_READWRITE | SYS_OPEN_CLOEXEC,
			0
		);
		Stack_Pop();
		if (Fd < 0) continue;

		sys_stat Stat;
		s32		 Result = Sys_FileStat(Fd, &Stat);
		if (Result < 0 || !SYS_STAT_MODE_IS_CHARACTER(Stat.Mode)) {
			Sys_Close(Fd);
			continue;
		}

		sys_drm_version Version = {};

		Result = DrmIoCtl(Fd, SYS_DRM_IOCTL_VERSION, &Version);
		if (Result < 0) {
			Sys_Close(Fd);
			continue;
		}

		Stack_Push();
		string GpuPath = FStringL(
			"/sys/dev/char/%d:%d/device\0",
			SYS_DEV_MAJOR(Stat.SpecialDeviceId),
			SYS_DEV_MINOR(Stat.SpecialDeviceId)
		);
		sys_fd GpuFd = Sys_Open(
			GpuPath.Text,
			SYS_OPEN_READONLY | SYS_OPEN_DIRECTORY | SYS_OPEN_CLOEXEC,
			0
		);
		Stack_Pop();
		if (GpuFd < 0) {
			Sys_Close(Fd);
			continue;
		}

		sys_stat GpuStat;
		Result = Sys_FileStat(GpuFd, &GpuStat);
		Sys_Close(GpuFd);
		if (Result < 0) {
			Sys_Close(Fd);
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
	Sys_Close(Device->Fd);
	Heap_FreeA(Device);
}

drm_node * nullable
OpenDrmRenderNodeFromDevice(heap * nonnull Heap, sys_dev Dev)
{
	drm_node		  *Node;
	drm_node_iterator *Iter = IterateDrmNodes(Heap, &Dev);
	while ((Node = NextDrmNode(Iter))) {
		sys_drm_node_type Type = DrmNodeType(Node);
		if (Type == SYS_DRM_TYPE_RENDER) break;
		FreeDrmNode(Node);
	}
	FreeDrmNodeIterator(Iter);
	return Node;
}
