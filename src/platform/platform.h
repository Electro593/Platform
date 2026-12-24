/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <os.h>
#include <shared.h>
#include <util/alloc.h>
#include <util/context.h>

struct thread {
	os_thread_handle * nonnull Handle;

	context	  Context;
	allocator Temp;
	
	s32 (*Callback)(void *UserData);
	void *UserData;
};

void InitContext();
void DestroyContext();
