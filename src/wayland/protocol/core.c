/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "protocol.h"

#include <platform/linux/linux.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>
#include <wayland/core.h>

void
DisplaySyncDone(wl_callback *This, u32 Data)
{
	(void) Data;
	*(bool *) This->UserData = true;
}

wl_display *
WlDisplay(heap *Heap)
{
	client *Client = CreateClient(Heap, -1, NString());
	if (!Client) return nullptr;
	return (wl_display *) &Client->Display->Object.Wl;
}

wl_display *
WlDisplayFromFd(heap *Heap, sys_fd SocketFd)
{
	client *Client = CreateClient(Heap, SocketFd, NString());
	if (!Client) return nullptr;
	return (wl_display *) &Client->Display->Object.Wl;
}

wl_display *
WlDisplayFromName(heap *Heap, string SocketName)
{
	client *Client = CreateClient(Heap, -1, SocketName);
	if (!Client) return nullptr;
	return (wl_display *) &Client->Display->Object.Wl;
}

string
WlClientErrorName(wl_client_error Code)
{
	switch (Code) {
		case WL_CLIENT_ERROR_DISCONNECTED	: return STR("disconnected");
		case WL_CLIENT_ERROR_NO_MEMORY		: return STR("no memory");
		case WL_CLIENT_ERROR_BUFFER_OVERFLOW: return STR("buffer overflow");
		case WL_CLIENT_ERROR_QUEUE_CLEANUP	: return STR("queue cleanup");
		case WL_CLIENT_ERROR_TOO_MANY_INTERFACES:
			return STR("too many interfaces");
		case WL_CLIENT_ERROR_TOO_MANY_OBJECTS : return STR("too many objects");
		case WL_CLIENT_ERROR_TOO_MANY_REFS	  : return STR("too many refs");
		case WL_CLIENT_ERROR_BAD_EVENT		  : return STR("bad event");
		case WL_CLIENT_ERROR_CROSSED_DISPLAYS : return STR("crossed displays");
		case WL_CLIENT_ERROR_UNKNOWN_INTERFACE: return STR("unknown interface");
		case WL_CLIENT_ERROR_VERSION_NOT_SUPPORTED:
			return STR("version not supported");
		case WL_CLIENT_ERROR_REQUEST_TOO_LARGE: return STR("request too large");
		case WL_CLIENT_ERROR_INVALID_ARGUMENT : return STR("invalid argument");
		default: return STR("unknown client error");
	}
}

exported string
WlDebugKindName(wl_debug_kind Kind)
{
	switch (Kind) {
		case WL_DEBUG_REQUEST_QUEUED : return STR("queued request");
		case WL_DEBUG_EVENT_RECEIVED : return STR("received event");
		case WL_DEBUG_EVENT_HANDLED	 : return STR("handled event");
		case WL_DEBUG_EVENT_UNHANDLED: return STR("unhandled event");
		case WL_DEBUG_EVENT_DROPPED_BY_OBJECT:
			return STR("event dropped by object");
		case WL_DEBUG_EVENT_DROPPED_BY_QUEUE:
			return STR("event dropped by queue");
		default: return STR("unknown debug kind");
	}
}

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
