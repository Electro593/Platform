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

typedef struct gbm_device  gbm_device;
typedef struct gbm_surface gbm_surface;
typedef struct gbm_bo	   gbm_bo;

typedef enum gbm_bo_flags : u32 {
	GBM_BO_USE_SCANOUT	 = (1 << 0),
	GBM_BO_USE_CURSOR	 = (1 << 1),
	GBM_BO_USE_RENDERING = (1 << 2),
	GBM_BO_USE_WRITE	 = (1 << 3),
	GBM_BO_USE_LINEAR	 = (1 << 4),
} gbm_bo_flags;

typedef enum gbm_bo_transfer_flags : u32 {
	GBM_BO_TRANSFER_READ	   = (1 << 0),
	GBM_BO_TRANSFER_WRITE	   = (1 << 1),
	GBM_BO_TRANSFER_READ_WRITE = (GBM_BO_TRANSFER_READ | GBM_BO_TRANSFER_WRITE),
} gbm_bo_transfer_flags;

typedef struct gbm_window {
	gbm_device * nonnull Device;

	u32						  Width;
	u32						  Height;
	linux_drm_format		  Format;
	linux_drm_format_modifier Modifier;

	gbm_bo * nonnull BufferObjects[2];
} gbm_window;

/**
 * @brief Loads libgbm and its symbols.
 *
 * You may call other Gbm functions after success. Note that not all Gbm
 * functions may be defined even if the load was successful, so you should check
 * for null pointers and have a fallback prepared if necessary.
 *
 * If libgbm was already loaded, LoadGbm() will return true as a no-op.
 *
 * @warning Do not call concurrently. Do not call any Gbm functions until
 * LoadGbm() succeeds.
 *
 * @retval true libgbm has been successfully loaded and function pointers have
 * been initialized.
 * @retval false libgbm could not be loaded.
 */
bool LoadGbm(void);

/**
 * @brief Unloads libgbm and its symbols.
 *
 * Note that the function pointers will not be cleared, so calling them may
 * attempt to execute arbitrary memory. Don't do that.
 *
 * @warning Afterward, do not call any Gbm functions unless LoadGbm() is called
 * successfully first.
 */
void UnloadGbm(void);

/**
 * @brief Get the last error when a Gbm function fails.
 *
 * @return linux_errno The errno reason for the failure.
 */
linux_errno GetGbmError(void);

/**
 * @brief Initializes a new set of gbm buffers with the specified parameters.
 *
 * @param Heap The heap to allocate the gbm object on
 * @param Device An open gbm device.
 * @param Width The buffers' width, in pixels.
 * @param Height The buffers' height, in pixels.
 * @param Format The buffers' format.
 * @param Modifier The buffers' modifier, or #DRM_FORMAT_MOD_INVALID for a
 * legacy buffer.
 * @param[out] GbmOut The constructed gbm object. Will only be modified on
 * success.
 * @return The created gbm window on success, or nullptr on error.
 */
gbm_window * nullable InitGbmWindow(
	heap * nonnull			  Heap,
	gbm_device * nonnull	  Device,
	u32						  Width,
	u32						  Height,
	linux_drm_format		  Format,
	linux_drm_format_modifier Modifier
);

/**
 * @brief Deinitializes and frees the given gbm buffers.
 *
 * @param[in] Gbm The buffers to free.
 */
void DeinitGbmWindow(gbm_window * nullable Gbm);

// clang-format off
#define GBM_IMPORTS(X) \
	X(BoCreate,               bo_create,                 gbm_bo * nullable,      gbm_device * nonnull GbmDevice, u32 Width, u32 Height, linux_drm_format Format, gbm_bo_flags Flags) \
	X(BoCreateWithModifiers,  bo_create_with_modifiers,  gbm_bo * nullable,      gbm_device * nonnull GbmDevice, u32 Width, u32 Height, linux_drm_format Format, linux_drm_format_modifier * nullable Modifiers, u32 ModifierCount) \
	X(BoCreateWithModifiers2, bo_create_with_modifiers2, gbm_bo * nullable,      gbm_device * nonnull GbmDevice, u32 Width, u32 Height, linux_drm_format Format, linux_drm_format_modifier * nullable Modifiers, u32 ModifierCount, gbm_bo_flags Flags) \
	X(BoDestroy,              bo_destroy,                void,                   gbm_bo * nonnull BufferObject) \
	X(BoGetBpp,               bo_get_bpp,                u32,                    gbm_bo * nonnull BufferObject) \
	X(BoGetFd,                bo_get_fd,                 linux_fd,                 gbm_bo * nonnull BufferObject) \
	X(BoGetFdForPlane,        bo_get_fd_for_plane,       linux_fd,                 gbm_bo * nonnull BufferObject, s32 Plane) \
	X(BoGetFormat,            bo_get_format,             linux_drm_format,         gbm_bo * nonnull BufferObject) \
	X(BoGetHeight,            bo_get_height,             u32,                    gbm_bo * nonnull BufferObject) \
	X(BoGetModifier,          bo_get_modifier,           u64,                    gbm_bo * nonnull BufferObject) \
	X(BoGetOffset,            bo_get_offset,             u32,                    gbm_bo * nonnull BufferObject, s32 Plane) \
	X(BoGetPlaneCount,        bo_get_plane_count,        s32,                    gbm_bo * nonnull BufferObject) \
	X(BoGetStride,            bo_get_stride,             u32,                    gbm_bo * nonnull BufferObject) \
	X(BoGetStrideForPlane,    bo_get_stride_for_plane,   u32,                    gbm_bo * nonnull BufferObject, s32 Plane) \
	X(BoGetWidth,             bo_get_width,              u32,                    gbm_bo * nonnull BufferObject) \
	X(BoMap,                  bo_map,                    void * nullable,        gbm_bo * nonnull BufferObject, u32 X, u32 Y, u32 Width, u32 Height, gbm_bo_transfer_flags Flags, u32 * nonnull Stride, void * nullable * nonnull MapData) \
	X(CreateDevice,           create_device,             gbm_device * nullable,  linux_fd DrmFd) \
	X(DeviceDestroy,          device_destroy,            void,                   gbm_device * nonnull Device) \
	X(DeviceGetFd,            device_get_fd,             linux_fd,                 gbm_device * nonnull Device) \
	X(SurfaceCreate,          surface_create,            gbm_surface * nullable, gbm_device * nonnull Device, u32 Width, u32 Height, linux_drm_format Format, u32 Flags) \
	X(SurfaceDestroy,         surface_destroy,           void,                   gbm_surface * nonnull Surface)
// clang-format on

#define X(N, M, R, ...) extern R (* nullable Gbm##N)(__VA_ARGS__);
GBM_IMPORTS(X)
#undef X
