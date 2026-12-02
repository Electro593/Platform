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
	string Name;
	string Format;
	u32	   Since;
	u32	   Until;

	const struct wl_interface * const *Constructors;
} wl_interface_method;

typedef struct wl_interface {
	string Name;
	u32	   MaxVersion;
	b08	   Deprecated;
	u16	   RequestCount;
	u16	   EventCount;

	const wl_interface_method *Requests;
	const wl_interface_method *Events;

	void (* const *VTable)(void);
} wl_interface;

typedef struct wl_display	  wl_display;
typedef struct wl_event_queue wl_event_queue;

EXPORTED wl_fixed WlFixed(u32 Whole, u08 Fraction);
EXPORTED r32	  WlFixedToR32(wl_fixed WlFixed);
EXPORTED wl_fixed WlFixedFromR32(r32 Value);

EXPORTED wl_string WlString(c08 *Text);
EXPORTED b08	   WlStringIsNull(wl_string WlString);
EXPORTED b08	   WlStringIsEmpty(wl_string WlString);
EXPORTED string	   WlStringToString(wl_string WlString);
EXPORTED wl_string WlStringFromString(string String);

EXPORTED wl_array WlArray(u32 Size, vptr Data);
EXPORTED b08	  WlArrayIsEmpty(wl_array WlArray);
EXPORTED wl_array WlArrayCopy(heap *Heap, wl_array Array);
EXPORTED void	  WlArrayFree(wl_array Array);

EXPORTED void WlObjectDestroy(wl_object *WlObject);

EXPORTED void
WlObjectLinkEventQueue(wl_object *WlObject, wl_event_queue *EventQueue);

EXPORTED void
WlObjectLinkEventQueue(wl_object *WlObject, wl_event_queue *EventQueue);
EXPORTED wl_event_queue *WlDisplayCreateEventQueue(wl_display *Display);
