/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "gbm.h"

#include "drm.h"

#include <platform/linux/linux.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>

static void * nullable G_LibGbm;
static sys_errno * nonnull (* nullable ErrnoLocation)(void);

#define X(N, M, R, ...) R (* nullable N)(__VA_ARGS__);
GBM_IMPORTS(X)
#undef X

sys_errno
Gbm_GetError(void)
{ return *ErrnoLocation(); }

bool
Gbm_Load(void)
{
	if (G_LibGbm) return true;

	void * nullable G_LibGbm =
		dlopen("libgbm.so.1", SYS_RTLD_LAZY | SYS_RTLD_LOCAL);
	if (!G_LibGbm) return false;

	ErrnoLocation = dlsym(G_LibGbm, "__errno_location");

#define X(N, M, R, ...) N = dlsym(G_LibGbm, #M);
	GBM_IMPORTS(X)
#undef X
}

void
Gbm_Unload(void)
{
	if (G_LibGbm) dlclose(G_LibGbm);
}

bool
Gbm_Init(
	sys_fd				DrmFd,
	u32					Width,
	u32					Height,
	drm_format			Format,
	drm_format_modifier Modifier,
	gbm * nonnull		GbmOut
)
{
	if (DrmFd < 0) return false;

	gbm Gbm = {
		.Width	= Width,
		.Height = Height,
		.Format = Format,
	};

	gbm_device * nullable Device = Gbm.Device = Gbm_CreateDevice(DrmFd);
	if (!Device) {
		FPrintL("Failed to create gbm device: code %m\n", Gbm_GetError());
		return false;
	}

	ARRAY_FOREACH_PTR (Gbm.BufferObjects) {
		if (Modifier != DRM_FORMAT_MOD_INVALID) {
			if (Gbm_BoCreateWithModifiers2) {
				*It = Gbm_BoCreateWithModifiers2(
					Gbm.Device,
					Width,
					Height,
					Format,
					&Modifier,
					1,
					GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING
				);

				if (!*It)
					*It = Gbm_BoCreateWithModifiers2(
						Gbm.Device,
						Width,
						Height,
						Format,
						&Modifier,
						1,
						GBM_BO_USE_RENDERING
					);
			} else if (Gbm_BoCreateWithModifiers) {
				*It = Gbm_BoCreateWithModifiers(
					Gbm.Device,
					Width,
					Height,
					Format,
					&Modifier,
					1
				);
			}
		} else {
			*It = Gbm_BoCreate(
				Gbm.Device,
				Width,
				Height,
				Format,
				GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING
			);

			if (!*It)
				*It = Gbm_BoCreate(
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
				Gbm_GetError()
			);

			ARRAY_FOREACH (Gbm.BufferObjects, It, I)
				if (I < Index) Gbm_BoDestroy(It);
			Gbm_DeviceDestroy(Gbm.Device);
			return false;
		}
	}

	FPrintL("Successfully initialized gbm!\n");
	*GbmOut = Gbm;
	return true;
}

void
Gbm_Deinit(gbm * nullable Gbm)
{
	if (!Gbm) return;

	ARRAY_FOREACH (Gbm->BufferObjects)
		if (It) Gbm_BoDestroy(It);

	if (Gbm->Device) Gbm_DeviceDestroy(Gbm->Device);

	Mem_Set(Gbm, 0, sizeof(gbm));
}
