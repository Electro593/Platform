/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <os/linux.h>
#include <shared.h>
#include <util/memory.h>

typedef struct drm_node {
	linux_fd   Fd;
	linux_stat Stat;
	linux_stat GpuStat;
} drm_node;

typedef struct drm_node_iterator {
	heap * nonnull Heap;
	linux_fd	   DirFd;

	usize Offset;
	usize Size;
	alignas(linux_dirent64) u08 DirEntries[512];
} drm_node_iterator;

s32 GetDrmMagicNumber(linux_fd Fd, u32 * nonnull MagicOut);

api(platform) bool DrmDevicesAreEqual(drm_node *A, drm_node *B);

api(platform) linux_drm_node_type DrmNodeType(drm_node * nonnull Device);

nodiscard() api(platform) drm_node_iterator * nullable
IterateDrmNodes(heap * nonnull Heap, const linux_dev * nullable Dev);

api(platform) void FreeDrmNodeIterator(drm_node_iterator * nullable Iter);

nodiscard() api(platform) drm_node * nullable
NextDrmNode(drm_node_iterator * nullable Iter);

api(platform) void FreeDrmNode(drm_node * nullable Device);

nodiscard() api(platform) drm_node * nullable
OpenDrmRenderNodeFromDevice(heap * nonnull Heap, linux_dev Dev);
