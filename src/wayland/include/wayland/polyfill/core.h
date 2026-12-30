/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <shared.h>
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

typedef struct wl_output_tracker wl_output_tracker;

typedef void (*wl_output_tracker_OnUpdate)(
	const wl_output * nonnull	This,
	wl_output_tracker * nonnull Tracker,
	void * nullable				UserData
);

api(wayland) wl_output_tracker * nullable TrackWlOutput(
	wl_output * nonnull					WlOutput,
	nullable wl_output_tracker_OnUpdate OnUpdate,
	void * nullable						UserData
);
api(wayland) void DestroyWlOutputTracker(wl_output_tracker * nullable Tracker);

api(wayland) const wl_output_state * nonnull
AcquireWlOutputState(wl_output_tracker * nonnull Tracker);
api(wayland) void ReleaseWlOutputState(wl_output_tracker * nonnull Tracker);
