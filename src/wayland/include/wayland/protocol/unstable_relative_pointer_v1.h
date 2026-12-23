/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "../../../linux/wire/macro.h"
#include "core.h"

#define ZWP_RELATIVE_POINTER_MANAGER_V1(Def, Btn, Req, Evt, C)               \
	Def(ZwpRelativePointerManagerV1,                                         \
		zwp_relative_pointer_manager_v1,                                     \
		WL_REGISTRY)                                                         \
	Req(D(C, Destroy))                                                       \
	Req(O(C, GetRelativePointer), N(ZWP_RELATIVE_POINTER_V1), O(WL_POINTER))

#define ZWP_RELATIVE_POINTER_V1(Def, Btn, Req, Evt, C) \
	Def(ZwpRelativePointerV1,                          \
		zwp_relative_pointer_v1,                       \
		ZWP_RELATIVE_POINTER_MANAGER_V1)               \
	Req(D(C, Destroy))                                 \
	Evt(O(C, RelativeMotion),                          \
		U(MicroTimeHigh),                              \
		U(MicroTimeLow),                               \
		R(DeltaX),                                     \
		R(DeltaY),                                     \
		R(UnacceleratedDeltaX),                        \
		R(UnacceleratedDeltaY))

WL_DECLARE_HEADER(ZWP_RELATIVE_POINTER_MANAGER_V1)
WL_DECLARE_HEADER(ZWP_RELATIVE_POINTER_V1)

WL_DEFINE_HEADER(ZWP_RELATIVE_POINTER_MANAGER_V1)
WL_DEFINE_HEADER(ZWP_RELATIVE_POINTER_V1)
