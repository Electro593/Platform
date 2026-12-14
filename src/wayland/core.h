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
#include <wayland/core.h>
#include <wayland/protocol/core.h>

typedef struct wl_output_data {
	heap * nonnull		Heap;
	wl_output * nonnull Shim;
	mutex_handle		Lock;

	wl_output_state State;
	wl_output_state Pending;
} wl_output_data;
