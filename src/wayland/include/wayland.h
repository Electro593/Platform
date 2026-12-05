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

typedef struct wl_display	  wl_display;
typedef struct wl_event_queue wl_event_queue;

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
	const u16	 RequestCount;
	const u16	 EventCount;

	const wl_interface_method * const Requests;
	const wl_interface_method * const Events;

	const struct {
		void (* const CreateShim)(void);
		void (* const LinkEventQueue)(void);
		void (* const DestroyClient)(void);
		void (* const * const Requests)(void);
	} VTable;
} wl_interface;

exported wl_fixed WlFixed(s32 Whole, u08 Fraction);
exported r32	  WlFixedToR32(wl_fixed WlFixed);
exported wl_fixed WlFixedFromR32(r32 Value);
exported r64	  WlFixedToR64(wl_fixed WlFixed);
exported wl_fixed WlFixedFromR64(r64 Value);

exported wl_array WlArray(wl_uint Size, void *Data);
exported wl_array WlArrayClone(heap *Heap, wl_array Array);
exported void	  WlArrayFree(wl_array Array);

exported wl_event_queue *WlEventQueueCreate(const wl_display *Display);
exported void			 WlEventQueueDestroy(wl_event_queue *WlEventQueue);
