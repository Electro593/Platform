/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "../../wli.h"
#include "core.h"

#define ZWP_RELATIVE_POINTER_MANAGER_V1(T, Q, E, C)                        \
	T(ZwpRelativePointerManagerV1,                                         \
	  zwp_relative_pointer_manager_v1,                                     \
	  WL_REGISTRY)                                                         \
	Q(D(C, Destroy))                                                       \
	Q(O(C, GetRelativePointer), N(ZWP_RELATIVE_POINTER_V1), O(WL_POINTER))

#define ZWP_RELATIVE_POINTER_V1(T, Q, E, C) \
	T(ZwpRelativePointerV1,                 \
	  zwp_relative_pointer_v1,              \
	  ZWP_RELATIVE_POINTER_MANAGER_V1)      \
	Q(D(C, Destroy))                        \
	E(O(C, RelativeMotion),                 \
	  U(MicroTimeHigh),                     \
	  U(MicroTimeLow),                      \
	  R(DeltaX),                            \
	  R(DeltaY),                            \
	  R(UnacceleratedDeltaX),               \
	  R(UnacceleratedDeltaY))

WLI_DECLARE_HEADER(ZWP_RELATIVE_POINTER_MANAGER_V1)
WLI_DECLARE_HEADER(ZWP_RELATIVE_POINTER_V1)

WLI_DEFINE_HEADER(ZWP_RELATIVE_POINTER_MANAGER_V1)
WLI_DEFINE_HEADER(ZWP_RELATIVE_POINTER_V1)
