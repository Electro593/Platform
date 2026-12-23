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
#include "object.h"
#include "timeout.h"

#include <shared.h>
#include <util/scalar.h>
#include <wayland/wire.h>

#define MAX_REQUEST_SIZE  U16_MAX
#define MAX_REQUEST_WORDS (MAX_REQUEST_SIZE / sizeof(wl_uint))

typedef struct request {
	client		 *Client;
	const object *Object;

	const wl_interface_method *Method;

	usize FileCount;
	usize FileCountToSkip;
	bool  FilesOverflowed;

	timeout Timeout;
	usize	ArgIndex;
} request;

void HandleRequest(const object *WlObject, u16 Opcode, ...);
void HandleDestroy(object *WlObject, u16 Opcode, ...);
