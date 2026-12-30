/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "gbm.h"

#include <os/linux.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>

static void * nullable G_LibGbm;
static linux_errno * nonnull (* nullable ErrnoLocation)(void);

#define X(N, M, R, ...) R (* nullable Gbm##N)(__VA_ARGS__);
GBM_IMPORTS(X)
#undef X

bool
LoadGbm(void)
{
	if (G_LibGbm) return true;

	G_LibGbm = dlopen("libgbm.so.1", LINUX_RTLD_LAZY | LINUX_RTLD_LOCAL);
	if (!G_LibGbm) return false;

	ErrnoLocation = dlsym(G_LibGbm, "__errno_location");

#define X(N, M, R, ...) Gbm##N = dlsym(G_LibGbm, "gbm_" #M);
	GBM_IMPORTS(X)
#undef X

	return true;
}

void
UnloadGbm(void)
{
	if (G_LibGbm) dlclose(G_LibGbm);
}

linux_errno
GetGbmError(void)
{ return *ErrnoLocation(); }

gbm_window * nullable
InitGbmWindow(
	heap * nonnull			  Heap,
	gbm_device * nonnull	  Device,
	u32						  Width,
	u32						  Height,
	linux_drm_format		  Format,
	linux_drm_format_modifier Modifier
)
{
	gbm_window Gbm = {
		.Device	  = Device,
		.Width	  = Width,
		.Height	  = Height,
		.Format	  = Format,
		.Modifier = Modifier
	};

	ARRAY_FOREACH_PTR (Gbm.BufferObjects) {
		gbm_bo *Bo = nullptr;

		if (Modifier != DRM_FORMAT_MOD_INVALID) {
			if (GbmBoCreateWithModifiers2) {
				Bo = GbmBoCreateWithModifiers2(
					Gbm.Device,
					Width,
					Height,
					Format,
					&Modifier,
					1,
					GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING
				);

				if (!Bo)
					Bo = GbmBoCreateWithModifiers2(
						Gbm.Device,
						Width,
						Height,
						Format,
						&Modifier,
						1,
						GBM_BO_USE_RENDERING
					);
			} else if (GbmBoCreateWithModifiers) {
				Bo = GbmBoCreateWithModifiers(
					Gbm.Device,
					Width,
					Height,
					Format,
					&Modifier,
					1
				);
			}
		} else {
			Bo = GbmBoCreate(
				Gbm.Device,
				Width,
				Height,
				Format,
				GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING
			);

			if (!Bo)
				Bo = GbmBoCreate(
					Gbm.Device,
					Width,
					Height,
					Format,
					GBM_BO_USE_RENDERING
				);
		}

		if (!Bo) {
			FPrintL(
				"Failed to create gbm buffer object: code %m\n",
				GetGbmError()
			);

			ARRAY_FOREACH (Gbm.BufferObjects, Jt, I)
				if (I < Index) GbmBoDestroy(Jt);
			return nullptr;
		}

		*It = Bo;
	}

	FPrintL("Successfully initialized gbm!\n");
	gbm_window *GbmOut = Heap_AllocateA(Heap, sizeof(Gbm));
	*GbmOut			   = Gbm;
	return GbmOut;
}

void
DeinitGbmWindow(gbm_window * nullable Gbm)
{
	if (!Gbm) return;

	ARRAY_FOREACH (Gbm->BufferObjects)
		if (It) GbmBoDestroy(It);

	Heap_FreeA(Gbm);
}
