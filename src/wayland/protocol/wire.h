/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "wli.h"

#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>

typedef s32	   wl_int;
typedef u32	   wl_uint;
typedef u32	   wl_fixed;
typedef s32	   wl_file;
typedef string wl_string;

typedef struct wl_array {
	u32	 Size;
	u32 *Data;
} wl_array;

WLI_DECLARE_HEADER(WL_OBJECT)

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
	const b08	 Deprecated;
	const u16	 RequestCount;
	const u16	 EventCount;

	const wl_interface_method * const Requests;
	const wl_interface_method * const Events;

	void (* const * const VTable)(void);
} wl_interface;

typedef struct wl_display	  wl_display;
typedef struct wl_event_queue wl_event_queue;

exported wl_fixed WlFixed(u32 Whole, u08 Fraction);
exported r32	  WlFixedToR32(wl_fixed WlFixed);
exported wl_fixed WlFixedFromR32(r32 Value);

exported wl_string WlString(c08 *Text);
exported b08	   WlStringIsNull(wl_string WlString);
exported b08	   WlStringIsEmpty(wl_string WlString);
exported string	   WlStringToString(wl_string WlString);
exported wl_string WlStringFromString(string String);

exported wl_array WlArray(u32 Size, vptr Data);
exported b08	  WlArrayIsEmpty(wl_array WlArray);
exported wl_array WlArrayCopy(heap *Heap, wl_array Array);
exported void	  WlArrayFree(wl_array Array);

exported wl_event_queue *WlEventQueueCreate(wl_display *Display);
exported void			 WlEventQueueDestroy(wl_event_queue *WlEventQueue);
