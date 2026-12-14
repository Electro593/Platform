/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "gbm.h"

#include <platform/linux.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>

static void * nullable G_LibGbm;
static sys_errno * nonnull (* nullable ErrnoLocation)(void);

#define X(N, M, R, ...) R (* nullable N)(__VA_ARGS__);
GBM_IMPORTS(X)
#undef X

bool
LoadGbm(void)
{
	if (G_LibGbm) return true;

	G_LibGbm = dlopen("libgbm.so.1", SYS_RTLD_LAZY | SYS_RTLD_LOCAL);
	if (!G_LibGbm) return false;

	ErrnoLocation = dlsym(G_LibGbm, "__errno_location");

#define X(N, M, R, ...) N = dlsym(G_LibGbm, #M);
	GBM_IMPORTS(X)
#undef X

	return true;
}

void
UnloadGbm(void)
{
	if (G_LibGbm) dlclose(G_LibGbm);
}

sys_errno
GetGbmError(void)
{ return *ErrnoLocation(); }

bool
InitGbmWindow(
	sys_fd				 DrmFd,
	u32					 Width,
	u32					 Height,
	sys_drm_format			 Format,
	sys_drm_format_modifier	 Modifier,
	gbm_window * nonnull GbmOut
)
{
	if (DrmFd < 0) return false;

	gbm_window Gbm = {
		.Width	= Width,
		.Height = Height,
		.Format = Format,
	};

	gbm_device * nullable Device = Gbm.Device = GbmCreateDevice(DrmFd);
	if (!Device) {
		FPrintL("Failed to create gbm device: code %m\n", GetGbmError());
		return false;
	}

	ARRAY_FOREACH_PTR (Gbm.BufferObjects) {
		if (Modifier != DRM_FORMAT_MOD_INVALID) {
			if (GbmBoCreateWithModifiers2) {
				*It = GbmBoCreateWithModifiers2(
					Gbm.Device,
					Width,
					Height,
					Format,
					&Modifier,
					1,
					GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING
				);

				if (!*It)
					*It = GbmBoCreateWithModifiers2(
						Gbm.Device,
						Width,
						Height,
						Format,
						&Modifier,
						1,
						GBM_BO_USE_RENDERING
					);
			} else if (GbmBoCreateWithModifiers) {
				*It = GbmBoCreateWithModifiers(
					Gbm.Device,
					Width,
					Height,
					Format,
					&Modifier,
					1
				);
			}
		} else {
			*It = GbmBoCreate(
				Gbm.Device,
				Width,
				Height,
				Format,
				GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING
			);

			if (!*It)
				*It = GbmBoCreate(
					Gbm.Device,
					Width,
					Height,
					Format,
					GBM_BO_USE_RENDERING
				);
		}

		if (!*It) {
			FPrintL(
				"Failed to create gbm buffer object: code %m\n",
				GetGbmError()
			);

			ARRAY_FOREACH (Gbm.BufferObjects, Bo, I)
				if (I < Index) GbmBoDestroy(Bo);
			GbmDeviceDestroy(Gbm.Device);
			return false;
		}
	}

	FPrintL("Successfully initialized gbm!\n");
	*GbmOut = Gbm;
	return true;
}

void
DeinitGbmWindow(gbm_window * nonnull Gbm)
{
	ARRAY_FOREACH (Gbm->BufferObjects)
		if (It) GbmBoDestroy(It);

	if (Gbm->Device) GbmDeviceDestroy(Gbm->Device);

	Mem_Set(Gbm, 0, sizeof(gbm_window));
}
