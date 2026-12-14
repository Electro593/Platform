/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <platform/linux/drm.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <wayland/protocol/core.h>
#include <wayland/protocol/stable_linux_dmabuf_v1.h>
#include <wayland/stable_linux_dmabuf_v1.h>

typedef struct zwp_linux_buffer_params_v1_data {
	heap * nonnull				  Heap;
	zwp_linux_dmabuf_v1 * nonnull Shim;
	mutex_handle				  Lock;

	wl_buffer * nullable Buffer;
} zwp_linux_buffer_params_v1_data;

typedef struct zwp_linux_dmabuf_feedback_v1_data {
	heap * nonnull						   Heap;
	zwp_linux_dmabuf_feedback_v1 * nonnull Shim;
	mutex_handle						   Lock;

	zwp_linux_dmabuf_feedback_v1_state State;
	zwp_linux_dmabuf_feedback_v1_state Pending;

	drm_node * nullable					 MainDevice;
	zwp_linux_dmabuf_feedback_v1_tranche PendingTranche;
} zwp_linux_dmabuf_feedback_v1_data;

typedef struct zwp_linux_dmabuf_v1_data {
	heap * nonnull				  Heap;
	zwp_linux_dmabuf_v1 * nonnull Shim;
	mutex_handle				  Lock;

	zwp_linux_dmabuf_v1_state State;

	hashmap LegacyFormatTable;
} zwp_linux_dmabuf_v1_data;
