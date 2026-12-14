/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <platform/linux.h>
#include <shared.h>
#include <util/memory.h>

typedef struct drm_node {
	sys_fd	 Fd;
	sys_stat Stat;
	sys_stat GpuStat;
} drm_node;

typedef struct drm_node_iterator {
	heap * nonnull Heap;
	sys_fd		   DirFd;

	usize		 Index;
	usize		 Count;
	sys_dirent64 DirEntries[16];
} drm_node_iterator;

s32 GetDrmMagicNumber(sys_fd Fd, u32 * nonnull MagicOut);

bool DrmDevicesAreEqual(drm_node *A, drm_node *B);

sys_drm_node_type DrmNodeType(drm_node * nonnull Device);

nodiscard() drm_node_iterator * nullable
IterateDrmNodes(heap * nonnull Heap, const sys_dev * nullable Dev);
void FreeDrmNodeIterator(drm_node_iterator * nullable Iter);
nodiscard() drm_node * nullable NextDrmNode(drm_node_iterator * nullable Iter);
void							FreeDrmNode(drm_node							*nullable Device);

nodiscard() drm_node * nullable
OpenDrmRenderNodeFromDevice(heap * nonnull Heap, sys_dev Dev);
