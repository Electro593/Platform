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

#include <shared.h>

typedef struct wayland_dmabuf_tranche_entry {
	wayland_array									   Device;
	wayland_array									   FormatIndices;
	wayland_zwp_linux_dmabuf_feedback_v1_tranche_flags Flags;
} wayland_dmabuf_tranche_entry;

typedef struct wayland_seat_entry {
	wayland_seat		   *Seat;
	u32						GlobalName;
	string					Name;
	wayland_seat_capability Capabilities;

	wayland_pointer					*Pointer;
	v2r32							 PointerPos;
	wayland_zwp_relative_pointer_v1 *ZwpRelativePointerV1;

	wayland_keyboard			  *Keyboard;
	wayland_keyboard_keymap_format KeymapFormat;
	vptr						   KeymapData;
	usize						   KeymapSize;
} wayland_seat_entry;

typedef struct wayland_dmabuf_format_entry {
	drm_format			Format;
	drm_format_modifier Modifier;
} wayland_dmabuf_format_entry;

typedef struct wayland_window_state {
	b08 Initialized;

	wayland_surface		 *Surface;
	wayland_xdg_surface	 *XdgSurface;
	wayland_xdg_toplevel *XdgToplevel;

	s32 Width;
	s32 Height;

	u32				  BackBufferIndex;
	wayland_buffer	 *Buffers[2];
	wayland_callback *FrameCallback;
} wayland_window_state;

typedef struct wayland_state {
	wayland_event_queue EventQueue;

	thread_handle EventThread;
	atomic b08	  ThreadRunning;

	wayland_display	 *Display;
	wayland_registry *Registry;

	wayland_compositor						*Compositor;
	u32										 CompositorName;
	wayland_fixes							*Fixes;
	u32										 FixesName;
	wayland_xdg_wm_base						*XdgWmBase;
	u32										 XdgWmBaseName;
	wayland_zwp_linux_dmabuf_v1				*ZwpLinuxDmabufV1;
	u32										 ZwpLinuxDmabufV1Name;
	wayland_zwp_relative_pointer_manager_v1 *ZwpRelativePointerManagerV1;
	u32										 ZwpRelativePointerManagerV1Name;

	s32					DrmFd;
	drm_format			DrmFormat;
	drm_format_modifier DrmFormatModifier;

	gbm Gbm;
	egl Egl;

	mutex_handle SyncLock;
	b08			 Syncing;

	usize						 DrmFormatsSize;
	wayland_dmabuf_format_entry *DrmFormats;
	ARRAY_LIST(wayland_dmabuf_tranche_entry) DrmTranches;

	wayland_window_state Window;

	s32						 PreferredBufferScale;
	wayland_output_transform PreferredBufferTransform;
	v2s32					 MaxWindowSize;
	v2s32					 PreferredWindowSize;

	wayland_seat_entry Seat;
} wayland_state;

exported b08  Wayland_TryInit(void);
exported void Wayland_Deinit(void);
exported wayland_surface *
Wayland_CreateGLWindow(c08 *Title, usize Width, usize Height);
exported void Wayland_SwapBuffers(void);
