/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "protocol.h"

#include <wayland/core.h>

WL_DEFINE_SOURCE(WL_DISPLAY)
WL_DEFINE_SOURCE(WL_REGISTRY)
WL_DEFINE_SOURCE(WL_CALLBACK)
WL_DEFINE_SOURCE(WL_COMPOSITOR)
WL_DEFINE_SOURCE(WL_SHM_POOL)
WL_DEFINE_SOURCE(WL_SHM)
WL_DEFINE_SOURCE(WL_BUFFER)
WL_DEFINE_SOURCE(WL_DATA_OFFER)
WL_DEFINE_SOURCE(WL_DATA_SOURCE)
WL_DEFINE_SOURCE(WL_DATA_DEVICE)
WL_DEFINE_SOURCE(WL_DATA_DEVICE_MANAGER)
WL_DEFINE_SOURCE(WL_SHELL)
WL_DEFINE_SOURCE(WL_SHELL_SURFACE)
WL_DEFINE_SOURCE(WL_SURFACE)
WL_DEFINE_SOURCE(WL_SEAT)
WL_DEFINE_SOURCE(WL_POINTER)
WL_DEFINE_SOURCE(WL_KEYBOARD)
WL_DEFINE_SOURCE(WL_TOUCH)
WL_DEFINE_SOURCE(WL_OUTPUT)
WL_DEFINE_SOURCE(WL_REGION)
WL_DEFINE_SOURCE(WL_SUBCOMPOSITOR)
WL_DEFINE_SOURCE(WL_SUBSURFACE)
WL_DEFINE_SOURCE(WL_FIXES)

wl_display *
WlDisplay(void)
{
	client *Client = CreateConnection();
	if (!Client) return nullptr;
	return (wl_display *) &Client->Display->Object.Wl;
}
