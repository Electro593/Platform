/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>
#include <util/vector.h>
#include <wayland/protocol/core.h>

#pragma once

typedef struct output_state {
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
} output_state;

typedef struct wayland_output {
	heap * nonnull		Heap;
	wl_output * nonnull Shim;

	mutex_handle StateLock;
	output_state State;
	output_state Pending;
} wayland_output;

exported wl_output *
WlOutputInit(wl_output * nonnull WlOutput, heap * nonnull Heap);
exported void WlOutputDestroy(wl_output * nonnull WlOutput);

exported const output_state * nonnull
WlOutputAcquire(wl_output * nonnull WlOutput);
exported void WlOutputRelease(wl_output * nonnull WlOutput);
