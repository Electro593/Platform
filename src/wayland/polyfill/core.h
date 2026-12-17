/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <wayland/polyfill/core.h>
#include <wayland/protocol/core.h>

struct wl_output_tracker {
	wl_output * nonnull Wl;
	heap * nonnull		Heap;
	mutex_handle		Lock;

	void * nullable						UserData;
	nullable wl_output_tracker_OnUpdate OnUpdate;

	wl_output_state State;
	wl_output_state Pending;
};
