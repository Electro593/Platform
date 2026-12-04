/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "../../wli.h"
#include "core.h"

#include <platform/linux/wayland/drm.h>
#include <shared.h>

#define ZWP_LINUX_DMABUF_V1(T, Q, E, C)                             \
	T(ZwpLinuxDmabufV1, zwp_linux_dmabuf_v1, WL_REGISTRY, 6)        \
	Q(D(C, Destroy))                                                \
	Q(O(C, CreateParams), N(ZWP_LINUX_BUFFER_PARAMS_V1))            \
	Q(O(C, GetDefaultFeedback, 4), N(ZWP_LINUX_DMABUF_FEEDBACK_V1)) \
	Q(O(C, GetSurfaceFeedback, 4),                                  \
	  N(ZWP_LINUX_DMABUF_FEEDBACK_V1),                              \
	  O(WL_SURFACE))                                                \
	E(O(C, Format, 1, 3), U(Format, drm_format))                    \
	E(O(C, Modifier, 3, 3),                                         \
	  U(Format, drm_format),                                        \
	  U(ModifierHigh),                                              \
	  U(ModifierLow))

#define ZWP_LINUX_BUFFER_PARAMS_V1(T, Q, E, C)                                 \
	T(ZwpLinuxBufferParamsV1, zwp_linux_buffer_params_v1, ZWP_LINUX_DMABUF_V1) \
	Q(D(C, Destroy))                                                           \
	Q(O(C, Add),                                                               \
	  F(Fd),                                                                   \
	  U(PlaneIndex),                                                           \
	  U(Offset),                                                               \
	  U(Stride),                                                               \
	  U(ModifierHigh),                                                         \
	  U(ModifierLow))                                                          \
	Q(O(C, Create),                                                            \
	  I(Width),                                                                \
	  I(Height),                                                               \
	  U(Format, drm_format),                                                   \
	  U(Flags, zwp_linux_buffer_params_v1_flags))                              \
	Q(O(C, CreateImmed, 2),                                                    \
	  N(WL_BUFFER),                                                            \
	  I(Width),                                                                \
	  I(Height),                                                               \
	  U(Format, drm_format),                                                   \
	  U(Flags, zwp_linux_buffer_params_v1_flags))                              \
	Q(O(C, SetSamplingDevice, 6), A(Device))                                   \
	E(O(C, Created), N(WL_BUFFER))                                             \
	E(O(C, Failed))

typedef enum zwp_linux_buffer_params_v1_error : u32 {
	ZWP_LINUX_BUFFER_PARAMS_V1_ERROR_ALREADY_USED		= 0,
	ZWP_LINUX_BUFFER_PARAMS_V1_ERROR_PLANE_IDX			= 1,
	ZWP_LINUX_BUFFER_PARAMS_V1_ERROR_PLANE_SET			= 2,
	ZWP_LINUX_BUFFER_PARAMS_V1_ERROR_INCOMPLETE			= 3,
	ZWP_LINUX_BUFFER_PARAMS_V1_ERROR_INVALID_FORMAT		= 4,
	ZWP_LINUX_BUFFER_PARAMS_V1_ERROR_INVALID_DIMENSIONS = 5,
	ZWP_LINUX_BUFFER_PARAMS_V1_ERROR_OUT_OF_BOUNDS		= 6,
	ZWP_LINUX_BUFFER_PARAMS_V1_ERROR_INVALID_WL_BUFFER	= 7,
	ZWP_LINUX_BUFFER_PARAMS_V1_ERROR_INVALID_DEV_T_SIZE = 8,  // v6
} zwp_linux_buffer_params_v1_error;

typedef enum zwp_linux_buffer_params_v1_flags : u32 {
	ZWP_LINUX_BUFFER_PARAMS_V1_FLAGS_Y_INVERT	  = 0x01,
	ZWP_LINUX_BUFFER_PARAMS_V1_FLAGS_INTERLACED	  = 0x02,
	ZWP_LINUX_BUFFER_PARAMS_V1_FLAGS_BOTTOM_FIRST = 0x04,
} zwp_linux_buffer_params_v1_flags;

#define ZWP_LINUX_DMABUF_FEEDBACK_V1(T, Q, E, C) \
	T(ZwpLinuxDmabufFeedbackV1,                  \
	  zwp_linux_dmabuf_feedback_v1,              \
	  ZWP_LINUX_DMABUF_V1)                       \
	Q(D(C, Destroy))                             \
	E(O(C, Done))                                \
	E(O(C, Format_table), F(Fd), U(Size))        \
	E(O(C, Main_device, 1, 6), A(Device))        \
	E(O(C, Tranche_done))                        \
	E(O(C, Tranche_target_device), A(Device))    \
	E(O(C, Tranche_formats), A(Indices))         \
	E(O(C, Tranche_flags), U(Flags, zwp_linux_dmabuf_feedback_v1_tranche_flags))

typedef enum zwp_linux_dmabuf_feedback_v1_tranche_flags : u32 {
	ZWP_LINUX_DMABUF_FEEDBACK_V1_TRANCHE_FLAGS_SCANOUT	= 0x01,	 // v4
	ZWP_LINUX_DMABUF_FEEDBACK_V1_TRANCHE_FLAGS_SAMPLING = 0x02,	 // v6
} zwp_linux_dmabuf_feedback_v1_tranche_flags;

WLI_DECLARE_HEADER(ZWP_LINUX_DMABUF_V1)
WLI_DECLARE_HEADER(ZWP_LINUX_BUFFER_PARAMS_V1)
WLI_DECLARE_HEADER(ZWP_LINUX_DMABUF_FEEDBACK_V1)

WLI_DEFINE_HEADER(ZWP_LINUX_DMABUF_V1)
WLI_DEFINE_HEADER(ZWP_LINUX_BUFFER_PARAMS_V1)
WLI_DEFINE_HEADER(ZWP_LINUX_DMABUF_FEEDBACK_V1)
