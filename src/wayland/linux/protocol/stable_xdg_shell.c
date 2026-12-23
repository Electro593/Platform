/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "protocol.h"

#include <wayland/protocol/stable_xdg_shell.h>

WL_DEFINE_SOURCE(XDG_WM_BASE)
WL_DEFINE_SOURCE(XDG_POSITIONER)
WL_DEFINE_SOURCE(XDG_SURFACE)
WL_DEFINE_SOURCE(XDG_TOPLEVEL)
WL_DEFINE_SOURCE(XDG_POPUP)
