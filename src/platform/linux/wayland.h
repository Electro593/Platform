/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "egl.h"
#include "gbm.h"

#include <platform/linux.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <util/string.h>
#include <util/vector.h>
#include <wayland/polyfill/stable_linux_dmabuf_v1.h>
#include <wayland/protocol/core.h>
#include <wayland/protocol/stable_xdg_shell.h>
#include <wayland/protocol/unstable_relative_pointer_v1.h>
#include <wayland/wire.h>

typedef struct surface_config {
	v2s32	 Size;
	v2s32	 Bounds;
	wl_array States;
	wl_array Capabilities;
} surface_config;

typedef struct surface_state {
	bool Configured;

	sys_fd FrameEvent;

	wl_surface * nullable	Surface;
	wl_output * nullable	Output;
	xdg_surface * nullable	XdgSurface;
	xdg_toplevel * nullable XdgToplevel;
	wl_callback * nullable	FrameCallback;

	bool											FeedbackUpdated;
	zwp_linux_dmabuf_v1_feedback_tracker * nullable Feedback;

	s32					PreferredBufferScale;
	wl_output_transform PreferredBufferTransform;

	bool		   PendingResize;
	surface_config PendingConfig;
	surface_config Config;

	gbm_window * nullable GbmWindow;
	egl_window * nullable EglWindow;

	u32					BackBufferIndex;
	wl_buffer * nonnull Buffers[2];
} surface_state;

typedef struct seat_state {
	wl_seat * nullable Seat;
	wl_seat_capability Capabilities;
	string			   Name;

	wl_pointer * nullable			   Pointer;
	zwp_relative_pointer_v1 * nullable RelPtr;

	wl_keyboard * nullable	  Keyboard;
	wl_keyboard_keymap_format KeymapFormat;
	usize					  KeymapSize;
	void * nullable			  KeymapData;
} seat_state;

// TODO: Handle concurrency
// TODO: Split frame events into a separate queue to prevent input spam from
// delaying them

typedef struct display_state {
	heap * nonnull Heap;

	wl_registry * nonnull Registry;
	wl_fixes * nullable	  Fixes;
	hashmap				  Globals;

	thread_handle EventThread;

	wl_compositor * nullable				   Compositor;
	xdg_wm_base * nullable					   WmBase;
	zwp_relative_pointer_manager_v1 * nullable RelPtrMgr;

	zwp_linux_dmabuf_v1_tracker * nullable			Dmabuf;
	zwp_linux_dmabuf_v1_feedback_tracker * nullable DefaultFeedback;

	gbm_device * nonnull GbmDevice;
	egl * nullable		 Egl;
} display_state;

wl_display * nullable CreateWaylandDisplay(heap * nonnull Heap);
void DestroyWaylandDisplay(wl_display * nullable Display);

wl_surface * nullable CreateWaylandSurface(
	wl_display * nonnull Display,
	string				 Title,
	s32					 Width,
	s32					 Height
);
void DestroyWaylandSurface(wl_surface * nullable Surface);

void SwapWaylandBuffers(wl_surface * nonnull Surface);
