/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>

typedef enum wl_client_warning {
	WL_CLIENT_WARNING_MIN = 0xFFFFFF00,
	WL_CLIENT_WARNING_MAX = 0xFFFFFF7F,

	WL_CLIENT_WARNING_WRITE_TIMEOUT = WL_CLIENT_WARNING_MIN,
	WL_CLIENT_WARNING_OBJECT_DEPRECATED,
} wl_client_warning;

typedef enum wl_client_error {
	WL_CLIENT_ERROR_MIN = 0xFFFFFF80,
	WL_CLIENT_ERROR_MAX = 0xFFFFFFFF,

	WL_CLIENT_ERROR_DISCONNECTED = WL_CLIENT_ERROR_MIN,
	WL_CLIENT_ERROR_WRITE_TIMEOUT,
	WL_CLIENT_ERROR_CROSSED_DISPLAYS,
	WL_CLIENT_ERROR_ACTIVE_QUEUE,
	WL_CLIENT_ERROR_TOO_MANY_OBJECTS,
	WL_CLIENT_ERROR_TOO_MANY_REFS,
	WL_CLIENT_ERROR_VERSION_NOT_SUPPORTED,
	WL_CLIENT_ERROR_REQUEST_TOO_LARGE,
	WL_CLIENT_ERROR_INVALID_ARGUMENT,
} wl_client_error;

typedef s32 wl_int;
typedef u32 wl_uint;
typedef s32 wl_fixed;
typedef s32 wl_file;

typedef string wl_string;

typedef struct wl_array {
	wl_uint	 Size;
	wl_uint *Data;
} wl_array;

typedef struct wl_object wl_object;

typedef struct wl_interface_method {
	const string Name;
	const string Format;
	const u32	 Since;
	const u32	 Until;

	const struct wl_interface * const * const Constructors;
} wl_interface_method;

typedef struct wl_interface {
	const string Name;
	const u32	 MaxVersion;
	const bool	 Deprecated;

	const u16 BuiltinCount;
	const u16 RequestCount;
	const u16 EventCount;

	const wl_interface_method * const Requests;
	const wl_interface_method * const Events;

	void (* const * const VTable)(void);
} wl_interface;

typedef struct wl_queue {
	bool (* const NextEvent)(struct wl_queue *This, s32 Timeout);
	void (* const Destroy)(struct wl_queue *This);
} wl_queue;

exported wl_fixed WlFixed(s32 Whole, u08 Fraction);
exported r32	  WlFixedToR32(wl_fixed Fixed);
exported wl_fixed WlFixedFromR32(r32 Value);
exported r64	  WlFixedToR64(wl_fixed Fixed);
exported wl_fixed WlFixedFromR64(r64 Value);

exported wl_array WlArray(wl_uint Size, void *Data);
exported wl_array WlArrayClone(heap *Heap, wl_array Array);
exported void	  WlArrayFree(wl_array Array);
