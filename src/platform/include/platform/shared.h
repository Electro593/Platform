/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <shared.h>

typedef struct platform_state  platform_state;
typedef struct platform_module platform_module;
typedef struct opengl_funcs	   opengl_funcs;

typedef struct datetime		datetime;
typedef struct timestamp	timestamp;
typedef struct mutex_handle mutex_handle;
typedef struct file_handle	file_handle;

#if defined(_WINDOWS)

	#include "win32.h"

struct datetime {
	win32_file_time Value;
};

struct timestamp {
	s64 Value;
};

struct mutex_handle {
	win32_handle Handle;
};

struct file_handle {
	win32_handle Handle;
};

typedef struct thread_handle {
	s32 ThreadId;
} thread_handle;

	#define NULL_FILE_HANDLE                             \
		(file_handle) { .Handle = INVALID_HANDLE_VALUE }

#elif defined(_LINUX)

	#include "linux.h"

struct datetime {
	linux_statx_timestamp Value;
};

struct timestamp {
	linux_timespec Value;
};

struct mutex_handle {
	atomic u32 Value;
};

struct file_handle {
	u32 FileDescriptor;
};

typedef struct thread_handle {
	linux_pthread PThread;
	void		 *ThreadData;
} thread_handle;

	#define NULL_FILE_HANDLE                                \
		(file_handle) { .FileDescriptor = LINUX_FILE_NONE }

#else
	#error Unsupported platform
#endif
