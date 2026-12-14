/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <platform/linux.h>
#include <platform/linux/drm.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <wayland/protocol/stable_linux_dmabuf_v1.h>

typedef struct zwp_linux_dmabuf_feedback_v1_format_table_entry {
	sys_drm_format			Format;
	sys_drm_format_modifier Modifier;
} zwp_linux_dmabuf_feedback_v1_format_table_entry;

typedef struct zwp_linux_dmabuf_feedback_v1_tranche {
	drm_node * nullable Device;

	array_list FormatTableIndices;

	zwp_linux_dmabuf_feedback_v1_tranche_flags Flags;
} zwp_linux_dmabuf_feedback_v1_tranche;

typedef struct zwp_linux_dmabuf_feedback_v1_state {
	usize													   FormatTableSize;
	zwp_linux_dmabuf_feedback_v1_format_table_entry * nullable FormatTable;

	array_list Tranches;
} zwp_linux_dmabuf_feedback_v1_state;

typedef struct zwp_linux_dmabuf_v1_state {
	zwp_linux_dmabuf_feedback_v1_state DefaultFeedback;
} zwp_linux_dmabuf_v1_state;

exported void ZwpLinuxDmabufFeedbackV1Init(
	zwp_linux_dmabuf_feedback_v1 * nonnull * nonnull This,
	heap * nonnull									 Heap
);
exported void
ZwpLinuxDmabufFeedbackV1Destroy(zwp_linux_dmabuf_feedback_v1 * nonnull This);

exported const zwp_linux_dmabuf_feedback_v1_state *
ZwpLinuxDmabufFeedbackV1AcquireState(
	zwp_linux_dmabuf_feedback_v1 * nonnull This
);
exported void ZwpLinuxDmabufFeedbackV1ReleaseState(
	zwp_linux_dmabuf_feedback_v1 * nonnull This
);

exported void ZwpLinuxDmabufV1Init(
	zwp_linux_dmabuf_v1 * nonnull * nonnull This,
	heap * nonnull							Heap
);
exported void ZwpLinuxDmabufV1Destroy(zwp_linux_dmabuf_v1 * nonnull This);

exported const zwp_linux_dmabuf_v1_state *
ZwpLinuxDmabufV1AcquireState(zwp_linux_dmabuf_v1 * nonnull This);
exported void ZwpLinuxDmabufV1ReleaseState(zwp_linux_dmabuf_v1 * nonnull This);
