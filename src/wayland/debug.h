/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "client.h"
#include "event.h"
#include "request.h"

#include <util/intrin.h>
#include <wayland/core.h>

void DebugRequest(
	client		  *Client,
	wl_debug_kind  Kind,
	const request *Request,
	va_list		   Args
);

void DebugEvent(client *Client, wl_debug_kind Kind, const event *Event);
