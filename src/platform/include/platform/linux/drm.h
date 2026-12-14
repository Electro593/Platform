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
#include <util/string.h>

#define DRM_FOURCC_CODE(A, B, C, D)                                        \
	((u32) (A) | ((u32) (B) << 8) | ((u32) (C) << 16) | ((u32) (D) << 24))

typedef enum drm_format {
	DRM_FORMAT_XRGB8888	   = DRM_FOURCC_CODE('X', 'R', '2', '4'),
	DRM_FORMAT_XBGR8888	   = DRM_FOURCC_CODE('X', 'B', '2', '4'),
	DRM_FORMAT_ARGB8888	   = DRM_FOURCC_CODE('A', 'R', '2', '4'),
	DRM_FORMAT_RGBX1010102 = DRM_FOURCC_CODE('R', 'X', '3', '0'),
} drm_format;

typedef enum drm_format_modifier : u64 {
	DRM_FORMAT_MOD_LINEAR  = 0,
	DRM_FORMAT_MOD_INVALID = 0x00FFFFFFFFFFFFFFull,
} drm_format_modifier;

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
