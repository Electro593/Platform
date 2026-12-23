/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <platform/linux.h>
#include <platform/linux/drm.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <wayland/polyfill/stable_linux_dmabuf_v1.h>
#include <wayland/protocol/core.h>
#include <wayland/protocol/stable_linux_dmabuf_v1.h>

struct zwp_linux_dmabuf_v1_tracker {
	zwp_linux_dmabuf_v1 * nonnull Wl;
	heap * nonnull				  Heap;

	wl_callback										 *LegacyCallback;
	hashmap											  LegacyFormatMap;
	zwp_linux_dmabuf_v1_format_table_entry * nullable LegacyFormatTable;
	sys_fd											  LegacyFormatTableFd;
	usize											  LegacyFormatTableSize;
};

struct zwp_linux_dmabuf_v1_feedback_tracker {
	zwp_linux_dmabuf_v1 * nonnull			Dmabuf;
	zwp_linux_dmabuf_feedback_v1 * nullable Wl;
	mutex_handle							Lock;

	void * nullable										   UserData;
	nullable zwp_linux_dmabuf_v1_feedback_tracker_OnUpdate OnUpdate;

	wl_callback * nullable LegacyCallback;

	zwp_linux_dmabuf_v1_feedback_state State;
	zwp_linux_dmabuf_v1_feedback_state Pending;

	drm_node * nullable			MainDevice;
	zwp_linux_dmabuf_v1_tranche PendingTranche;
};
