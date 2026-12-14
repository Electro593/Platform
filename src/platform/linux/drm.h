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

typedef enum drm_node_type {
	DRM_NODE_TYPE_PRIMARY = 0,	// Display & graphics control
	DRM_NODE_TYPE_CONTROL = 1,
	DRM_NODE_TYPE_RENDER  = 2,	// Non-display compute
	DRM_NODE_TYPE_COUNT
} drm_node_type;

typedef struct drm_device drm_device;

s32 GetDrmMagicNumber(sys_fd Fd, u32 * nonnull MagicOut);

bool DrmDevicesAreEqual(drm_device *A, drm_device *B);

drm_device * nullable
OpenDrmRenderNodeFromDevice(heap * nonnull Heap, sys_dev Dev);
void CloseDrmDevice(drm_device * nullable Device);
