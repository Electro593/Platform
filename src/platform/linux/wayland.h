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
#include <util/set.h>
#include <util/string.h>
#include <util/vector.h>
#include <wayland.h>
#include <wayland/core.h>
#include <wayland/stable-linux-dmabuf-v1.h>
#include <wayland/stable-xdg-shell.h>
#include <wayland/unstable-relative-pointer-v1.h>

// typedef struct wayland_dmabuf_tranche_entry {
// 	wayland_array									   Device;
// 	wayland_array									   FormatIndices;
// 	wayland_zwp_linux_dmabuf_feedback_v1_tranche_flags Flags;
// } wayland_dmabuf_tranche_entry;

// typedef struct wayland_dmabuf_format_entry {
// 	drm_format			Format;
// 	drm_format_modifier Modifier;
// } wayland_dmabuf_format_entry;

// typedef struct wayland_window_state {
// 	b08 Initialized;

// 	wayland_surface		 *Surface;
// 	wayland_xdg_surface	 *XdgSurface;
// 	wayland_xdg_toplevel *XdgToplevel;

// 	s32 Width;
// 	s32 Height;

// 	u32				  BackBufferIndex;
// 	wayland_buffer	 *Buffers[2];
// 	wayland_callback *FrameCallback;
// } wayland_window_state;

// typedef struct wayland_state {
// 	s32					DrmFd;
// 	drm_format			DrmFormat;
// 	drm_format_modifier DrmFormatModifier;

// 	gbm Gbm;
// 	egl Egl;

// 	mutex_handle SyncLock;
// 	b08			 Syncing;

// 	usize						 DrmFormatsSize;
// 	wayland_dmabuf_format_entry *DrmFormats;
// 	ARRAY_LIST(wayland_dmabuf_tranche_entry) DrmTranches;

// 	wayland_window_state Window;

// 	s32						 PreferredBufferScale;
// 	wayland_output_transform PreferredBufferTransform;
// 	v2s32					 MaxWindowSize;
// 	v2s32					 PreferredWindowSize;
// } wayland_state;

typedef struct surface_state {
} surface_state;

typedef struct seat_state {
	wl_seat_capability Capabilities;
	string			   Name;

	wl_pointer * nullable	 Pointer;
	zwp_relative_pointer_v1 *RelPtr;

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
	hashmap				  Globals;

	thread_handle EventThread;

	wl_compositor * nullable				   Compositor;
	wl_fixes * nullable						   Fixes;
	wl_seat * nullable						   Seat;
	xdg_wm_base * nullable					   WmBase;
	zwp_linux_dmabuf_v1 * nullable			   Dmabuf;
	zwp_relative_pointer_manager_v1 * nullable RelPtrMgr;

	seat_state SeatState;

	wl_surface	 *Surface;
	surface_state SurfaceState;
} display_state;

exported wl_display * nullable CreateWaylandDisplay(heap * nonnull Heap);

// exported void Wayland_Deinit(void);
// exported wayland_surface *
// Wayland_CreateGLWindow(c08 *Title, usize Width, usize Height);
// exported void Wayland_SwapBuffers(void);
