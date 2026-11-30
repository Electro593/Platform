/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "util/string.h"

typedef s32				 wl_int;
typedef u32				 wl_uint;
typedef u32				 wl_fixed;
typedef s32				 wl_file;
typedef string			 wl_string;
typedef struct wl_object wl_object;

typedef struct wl_array {
	u32	 Size;
	u32 *Data;
} wl_array;

typedef struct wl_interface_method {
	const c08 *Name;
	const c08 *Format;

	u32 Since;
	u32 Until;

	const struct wl_interface * const *Constructors;
} wl_interface_method;

typedef struct wl_interface {
	const c08 *Name;

	u32 MaxVersion;
	b08 Deprecated;
	u16 RequestCount;
	u16 EventCount;

	const wl_interface_method *Requests;
	const wl_interface_method *Events;

	void (* const *VTable)(void);
} wl_interface;

typedef struct wl_event_queue wl_event_queue;

wl_fixed WlFixed(u32 Whole, u08 Fraction);
r32		 WlFixedToR32(wl_fixed WlFixed);
wl_fixed WlFixedFromR32(r32 Value);

wl_string WlString(const c08 *Text);
b08		  WlStringIsNull(wl_string WlString);
b08		  WlStringIsEmpty(wl_string WlString);
string	  WlStringToString(wl_string WlString);
wl_string WlStringFromString(string String);

wl_array WlArray(u32 Size, vptr Data);
b08		 WlArrayIsEmpty(wl_array WlArray);

wl_event_queue *WlObjectEventQueue(const wl_object *WlObject);
void WlObjectSetEventQueue(wl_object *WlObject, wl_event_queue *WlEventQueue);

void *WlObjectUserData(const wl_object *WlObject);
void  WlObjectSetUserData(wl_object *WlObject, void *UserData);

void WlRequest(wl_object *WlObject, u16 Opcode, ...);
