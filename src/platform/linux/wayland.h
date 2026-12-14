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
#include "egl.h"
#include "gbm.h"

#include <platform/linux.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <util/string.h>
#include <util/vector.h>
#include <wayland.h>
#include <wayland/core.h>
#include <wayland/stable-linux-dmabuf-v1.h>
#include <wayland/stable-xdg-shell.h>
#include <wayland/unstable-relative-pointer-v1.h>

// typedef struct wayland_window_state {
// 	u32				  BackBufferIndex;
// 	wayland_buffer	 *Buffers[2];
// 	wayland_callback *FrameCallback;
// } wayland_window_state;

// typedef struct wayland_state {
// 	s32					DrmFd;

// 	gbm Gbm;
// 	egl Egl;
// } wayland_state;

typedef struct surface_config {
	v2s32	 Size;
	v2s32	 Bounds;
	wl_array States;
	wl_array Capabilities;
} surface_config;

typedef struct buffer_fmt_mod {
	drm_format			Format;
	drm_format_modifier Modifier;
} buffer_fmt_mod;

typedef struct buffer_tranche {
	drm_device * nullable Device;
	array_list			  FmtModIndices;

	zwp_linux_dmabuf_feedback_v1_tranche_flags Flags;
} buffer_tranche;

typedef struct buffer_feedback {
	bool									IsDone;
	zwp_linux_dmabuf_feedback_v1 * nullable Feedback;

	usize					  FmtModCount;
	buffer_fmt_mod * nullable FmtMods;

	drm_device * nullable MainDevice;

	buffer_tranche PartialTranche;
	array_list	   Tranches;
} buffer_feedback;

typedef struct surface_state {
	wl_surface * nullable	Surface;
	xdg_surface * nullable	XdgSurface;
	xdg_toplevel * nullable XdgToplevel;

	buffer_feedback Feedback;

	s32					PreferredBufferScale;
	wl_output_transform PreferredBufferTransform;

	bool		   PendingResize;
	surface_config PendingConfig;
	surface_config Config;

	gbm_window * nullable GbmWindow;
	egl_window * nullable EglWindow;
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

	zwp_relative_pointer_manager_v1 * nullable RelPtrMgr;

	zwp_linux_dmabuf_v1 * nullable Dmabuf;
	hashmap						   LegacyFmtMods;
	bool						   HasDefaultFeedback;
	buffer_feedback				   DefaultFeedback;

	wl_compositor * nullable Compositor;
	xdg_wm_base * nullable	 WmBase;

	egl * nullable Egl;
} display_state;

wl_display * nullable CreateWaylandDisplay(heap * nonnull Heap);
void				  DestroyWaylandDisplay(wl_display					*nullable Display);

wl_surface * nullable CreateWaylandSurface(
	wl_display * nonnull Display,
	string				 Title,
	s32					 Width,
	s32					 Height
);
void DestroyWaylandSurface(wl_surface * nullable Surface);
