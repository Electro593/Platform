/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "drm.h"

#include <platform/linux/linux.h>
#include <shared.h>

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

typedef struct gbm {
	gbm_device * nonnull Device;

	u32		   Width;
	u32		   Height;
	drm_format Format;

	gbm_bo * nonnull BufferObjects[2];
} gbm;

/**
 * @brief Loads libgbm and its symbols.
 *
 * You may call other Gbm functions after success. Note that not all Gbm
 * functions may be defined even if the load was successful, so you should check
 * for null pointers and have a fallback prepared if necessary.
 *
 * If libgbm was already loaded, Gbm_Load() will return true as a no-op.
 *
 * @warning Do not call concurrently. Do not call any Gbm functions until
 * Gbm_Load() succeeds.
 *
 * @retval true libgbm has been successfully loaded and function pointers have
 * been initialized.
 * @retval false libgbm could not be loaded.
 */
bool Gbm_Load(void);

/**
 * @brief Unloads libgbm and its symbols.
 *
 * Note that the function pointers will not be cleared, so calling them may
 * attempt to execute arbitrary memory. Don't do that.
 *
 * @warning Afterward, do not call any Gbm functions unless Gbm_Load is called
 * successfully first.
 */
void Gbm_Unload(void);

/**
 * @brief Initializes a new gbm buffer with the specified parameters.
 *
 * @param DrmFd An open drm device.
 * @param Width The buffer's width, in pixels.
 * @param Height The buffer's height, in pixels.
 * @param Format The buffer's format.
 * @param Modifier The buffer's modifier, or #DRM_FORMAT_MOD_INVALID for a
 * legacy buffer.
 * @param[out] GbmOut The constructed gbm object. Will only be modified on
 * success.
 * @retval true The buffer was successfully created and initialized.
 * @retval false Arguments were invalid, or the buffer could not be created.
 */
bool Gbm_Init(
	sys_fd				DrmFd,
	u32					Width,
	u32					Height,
	drm_format			Format,
	drm_format_modifier Modifier,
	gbm * nonnull		GbmOut
);

/**
 * @brief Deinitializes and frees the given gbm buffer.
 *
 * @param[in] Gbm The buffer to free.
 */
void Gbm_Deinit(gbm * nullable Gbm);

// clang-format off
#define GBM_IMPORTS(Imp) \
	Imp(Gbm_BoCreate,               gbm_bo_create,                 gbm_bo * nullable,      gbm_device * nonnull GbmDevice, u32 Width, u32 Height, drm_format Format, gbm_bo_flags Flags) \
	Imp(Gbm_BoCreateWithModifiers,  gbm_bo_create_with_modifiers,  gbm_bo * nullable,      gbm_device * nonnull GbmDevice, u32 Width, u32 Height, drm_format Format, drm_format_modifier * nullable Modifiers, u32 ModifierCount) \
	Imp(Gbm_BoCreateWithModifiers2, gbm_bo_create_with_modifiers2, gbm_bo * nullable,      gbm_device * nonnull GbmDevice, u32 Width, u32 Height, drm_format Format, drm_format_modifier * nullable Modifiers, u32 ModifierCount, gbm_bo_flags Flags) \
	Imp(Gbm_BoDestroy,              gbm_bo_destroy,                void,                   gbm_bo * nonnull BufferObject) \
	Imp(Gbm_BoGetFd,                gbm_bo_get_fd,                 sys_fd,                 gbm_bo * nonnull BufferObject) \
	Imp(Gbm_BoGetFdForPlane,        gbm_bo_get_fd_for_plane,       sys_fd,                 gbm_bo * nonnull BufferObject, s32 Plane) \
	Imp(Gbm_BoGetFormat,            gbm_bo_get_format,             drm_format,             gbm_bo * nonnull BufferObject) \
	Imp(Gbm_BoGetHeight,            gbm_bo_get_height,             u32,                    gbm_bo * nonnull BufferObject) \
	Imp(Gbm_BoGetModifier,          gbm_bo_get_modifier,           u64,                    gbm_bo * nonnull BufferObject) \
	Imp(Gbm_BoGetOffset,            gbm_bo_get_offset,             u32,                    gbm_bo * nonnull BufferObject, s32 Plane) \
	Imp(Gbm_BoGetPlaneCount,        gbm_bo_get_plane_count,        s32,                    gbm_bo * nonnull BufferObject) \
	Imp(Gbm_BoGetStride,            gbm_bo_get_stride,             u32,                    gbm_bo * nonnull BufferObject) \
	Imp(Gbm_BoGetStrideForPlane,    gbm_bo_get_stride_for_plane,   u32,                    gbm_bo * nonnull BufferObject, s32 Plane) \
	Imp(Gbm_BoGetWidth,             gbm_bo_get_width,              u32,                    gbm_bo * nonnull BufferObject) \
	Imp(Gbm_BoMap,                  gbm_bo_map,                    void * nullable,        gbm_bo * nonnull BufferObject, u32 X, u32 Y, u32 Width, u32 Height, gbm_bo_transfer_flags Flags, u32 * nonnull Stride, void * nullable * nonnull MapData) \
	Imp(Gbm_CreateDevice,           gbm_create_device,             gbm_device * nullable,  sys_fd DrmFd) \
	Imp(Gbm_DeviceDestroy,          gbm_device_destroy,            void,                   gbm_device * nonnull Device) \
	Imp(Gbm_SurfaceCreate,          gbm_surface_create,            gbm_surface * nullable, gbm_device * nonnull Device, u32 Width, u32 Height, drm_format Format, u32 Flags) \
	Imp(Gbm_SurfaceDestroy,         gbm_surface_destroy,           void,                   gbm_surface * nonnull Surface)
// clang-format on

#define X(N, M, R, ...) extern R (* nullable N)(__VA_ARGS__);
GBM_IMPORTS(X)
#undef X
