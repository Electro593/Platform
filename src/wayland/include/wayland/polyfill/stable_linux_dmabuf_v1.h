/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <os/linux.h>
#include <platform/linux/drm.h>
#include <shared.h>
#include <util/set.h>
#include <wayland/protocol/core.h>
#include <wayland/protocol/stable_linux_dmabuf_v1.h>
#include <wayland/wire.h>

typedef struct zwp_linux_dmabuf_v1_format_table_entry {
	linux_drm_format		  Format;
	u32						  _Padding;
	linux_drm_format_modifier Modifier;
} zwp_linux_dmabuf_v1_format_table_entry;

typedef struct zwp_linux_dmabuf_v1_tranche {
	drm_node * nullable Device;

	array_list FormatTableIndices;

	zwp_linux_dmabuf_feedback_v1_tranche_flags Flags;
} zwp_linux_dmabuf_v1_tranche;

typedef struct zwp_linux_dmabuf_v1_feedback_state {
	usize											  FormatTableSize;
	zwp_linux_dmabuf_v1_format_table_entry * nullable FormatTable;

	array_list Tranches;
} zwp_linux_dmabuf_v1_feedback_state;

typedef struct zwp_linux_dmabuf_v1_tracker zwp_linux_dmabuf_v1_tracker;

typedef struct zwp_linux_dmabuf_v1_feedback_tracker
	zwp_linux_dmabuf_v1_feedback_tracker;

typedef void (*zwp_linux_dmabuf_v1_feedback_tracker_OnUpdate)(
	zwp_linux_dmabuf_v1 * nonnull				   This,
	zwp_linux_dmabuf_v1_feedback_tracker * nonnull Tracker,
	void * nullable								   UserData
);

api(wayland) zwp_linux_dmabuf_v1_tracker * nullable
TrackZwpLinuxDmabufV1(zwp_linux_dmabuf_v1 * nonnull ZwpLinuxDmabufV1);
api(wayland) void
DestroyZwpLinuxDmabufV1Tracker(zwp_linux_dmabuf_v1_tracker * nonnull Tracker);

api(wayland) zwp_linux_dmabuf_v1_feedback_tracker * nullable
TrackZwpLinuxDmabufFeedbackV1(
	zwp_linux_dmabuf_v1_tracker * nonnull				   Tracker,
	wl_surface * nullable								   WlSurface,
	nullable zwp_linux_dmabuf_v1_feedback_tracker_OnUpdate OnUpdate,
	void * nullable										   UserData
);
api(wayland) void DestroyZwpLinuxDmabufFeedbackV1Tracker(
	zwp_linux_dmabuf_v1_feedback_tracker * nullable Tracker
);

api(wayland) const zwp_linux_dmabuf_v1_feedback_state *
AcquireZwpLinuxDmabufFeedbackV1State(
	zwp_linux_dmabuf_v1_feedback_tracker * nonnull Tracker
);
api(wayland) void ReleaseZwpLinuxDmabufFeedbackV1State(
	zwp_linux_dmabuf_v1_feedback_tracker * nonnull Tracker
);

api(wayland) zwp_linux_buffer_params_v1 * nullable
CreateZwpLinuxDmabufV1BufferParams(
	zwp_linux_dmabuf_v1_tracker * nonnull Tracker
);

api(wayland) wl_buffer * nullable CreateZwpLinuxDmabufV1Buffer(
	zwp_linux_buffer_params_v1 * nonnull This,
	wl_int								 Width,
	wl_int								 Height,
	linux_drm_format					 Format,
	zwp_linux_buffer_params_v1_flags	 Flags
);
