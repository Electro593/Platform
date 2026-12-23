/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "../../../linux/wire/macro.h"
#include "core.h"

#include <platform/linux.h>
#include <shared.h>

#define ZWP_LINUX_DMABUF_V1(Def, Btn, Req, Evt, C)                    \
	Def(ZwpLinuxDmabufV1, zwp_linux_dmabuf_v1, WL_REGISTRY, 6)        \
	Req(D(C, Destroy))                                                \
	Req(O(C, CreateParams), N(ZWP_LINUX_BUFFER_PARAMS_V1))            \
	Req(O(C, GetDefaultFeedback, 4), N(ZWP_LINUX_DMABUF_FEEDBACK_V1)) \
	Req(O(C, GetSurfaceFeedback, 4),                                  \
		N(ZWP_LINUX_DMABUF_FEEDBACK_V1),                              \
		O(WL_SURFACE))                                                \
	Evt(O(C, Format, 1, 3), U(Format, sys_drm_format))                \
	Evt(O(C, Modifier, 3, 3),                                         \
		U(Format, sys_drm_format),                                    \
		U(ModifierHigh),                                              \
		U(ModifierLow))

#define ZWP_LINUX_BUFFER_PARAMS_V1(Def, Btn, Req, Evt, C) \
	Def(ZwpLinuxBufferParamsV1,                           \
		zwp_linux_buffer_params_v1,                       \
		ZWP_LINUX_DMABUF_V1)                              \
	Req(D(C, Destroy))                                    \
	Req(O(C, Add),                                        \
		F(Fd),                                            \
		U(PlaneIndex),                                    \
		U(Offset),                                        \
		U(Stride),                                        \
		U(ModifierHigh),                                  \
		U(ModifierLow))                                   \
	Req(O(C, Create),                                     \
		I(Width),                                         \
		I(Height),                                        \
		U(Format, sys_drm_format),                        \
		U(Flags, zwp_linux_buffer_params_v1_flags))       \
	Req(O(C, CreateImmed, 2),                             \
		N(WL_BUFFER),                                     \
		I(Width),                                         \
		I(Height),                                        \
		U(Format, sys_drm_format),                        \
		U(Flags, zwp_linux_buffer_params_v1_flags))       \
	Req(O(C, SetSamplingDevice, 6), A(Device))            \
	Evt(O(C, Created), N(WL_BUFFER))                      \
	Evt(O(C, Failed))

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

#define ZWP_LINUX_DMABUF_FEEDBACK_V1(Def, Btn, Req, Evt, C)   \
	Def(ZwpLinuxDmabufFeedbackV1,                             \
		zwp_linux_dmabuf_feedback_v1,                         \
		ZWP_LINUX_DMABUF_V1)                                  \
	Req(D(C, Destroy))                                        \
	Evt(O(C, Done))                                           \
	Evt(O(C, FormatTable), F(Fd), U(Size))                    \
	Evt(O(C, MainDevice, 1, 6), A(Device))                    \
	Evt(O(C, TrancheDone))                                    \
	Evt(O(C, TrancheTargetDevice), A(Device))                 \
	Evt(O(C, TrancheFormats), A(Indices))                     \
	Evt(O(C, TrancheFlags),                                   \
		U(Flags, zwp_linux_dmabuf_feedback_v1_tranche_flags))

typedef enum zwp_linux_dmabuf_feedback_v1_tranche_flags : u32 {
	ZWP_LINUX_DMABUF_FEEDBACK_V1_TRANCHE_FLAGS_SCANOUT	= 0x01,	 // v4
	ZWP_LINUX_DMABUF_FEEDBACK_V1_TRANCHE_FLAGS_SAMPLING = 0x02,	 // v6
} zwp_linux_dmabuf_feedback_v1_tranche_flags;

WL_DECLARE_HEADER(ZWP_LINUX_DMABUF_V1)
WL_DECLARE_HEADER(ZWP_LINUX_BUFFER_PARAMS_V1)
WL_DECLARE_HEADER(ZWP_LINUX_DMABUF_FEEDBACK_V1)

WL_DEFINE_HEADER(ZWP_LINUX_DMABUF_V1)
WL_DEFINE_HEADER(ZWP_LINUX_BUFFER_PARAMS_V1)
WL_DEFINE_HEADER(ZWP_LINUX_DMABUF_FEEDBACK_V1)
