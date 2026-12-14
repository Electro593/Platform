/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <shared.h>
#include <util/memory.h>
#include <util/string.h>
#include <util/vector.h>
#include <wayland/protocol/core.h>

typedef struct wl_output_state {
	v2s32 Position;
	v2s32 PhysicalSize;
	v2s32 HardwareSize;
	s32	  RefreshRate;

	wl_output_mode		Mode;
	wl_output_subpixel	Subpixel;
	wl_output_transform Transform;
	s32					Scale;

	string Name;
	string Description;
	string Make;
	string Model;
} wl_output_state;

exported void
WlOutputInit(wl_output * nonnull * nonnull This, heap * nonnull Heap);
exported void WlOutputDestroy(wl_output * nonnull This);

exported const wl_output_state *WlOutputAcquireState(wl_output * nonnull This);
exported void WlOutputReleaseState(wl_output * nonnull This);
