/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "debug.h"

#include "client.h"
#include "event.h"
#include "object.h"
#include "request.h"

#include <util/intrin.h>
#include <util/memory.h>
#include <wayland.h>
#include <wayland/core.h>

static void
Debug(
	client					  *Client,
	wl_debug_kind			   Kind,
	const wl_interface		  *Interface,
	wl_uint					   ObjectId,
	wl_uint					   Version,
	const wl_interface_method *Method,
	wl_string				   Args
)
{
	wl_debug_kind Mask = AtomicFetch(&Client->DebugMask);
	if (!(Mask & Kind)) return;

	wl_debug_callback HandleDebug = AtomicFetch(&Client->HandleDebug);
	if (!HandleDebug) return;

	Stack_Push();
	HandleDebug(
		ClientDisplay(Client),
		Kind,
		Interface,
		ObjectId,
		Version,
		Method,
		Args
	);
	Stack_Pop();
}

void
DebugRequest(
	client		  *Client,
	wl_debug_kind  Kind,
	const request *Request,
	va_list		   Args
)
{
	// TODO
}

void
DebugEvent(client *Client, wl_debug_kind Kind, const event *Event)
{
	// TODO
}
