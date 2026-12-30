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

typedef struct datetime	   datetime;
typedef struct timestamp   timestamp;
typedef struct file_handle file_handle;

#if defined(_WINDOWS)

	#include <os/windows.h>

struct datetime {
	windows_file_time Value;
};

struct timestamp {
	s64 Value;
};

struct file_handle {
	windows_handle Handle;
};

	#define NULL_FILE_HANDLE                             \
		(file_handle) { .Handle = INVALID_HANDLE_VALUE }

#else

	#include <os/linux.h>

struct datetime {
	linux_statx_timestamp Value;
};

struct timestamp {
	linux_timespec Value;
};

struct file_handle {
	u32 FileDescriptor;
};

	#define NULL_FILE_HANDLE (file_handle){.FileDescriptor = -1}

#endif
