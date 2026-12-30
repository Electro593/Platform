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
#include <util/memory.h>
#include <util/string.h>

// FUTURE: Custom scanner to generate structs with xml docs, plus spec
// definitions for c files

typedef s32	   wl_int;
typedef u32	   wl_uint;
typedef s32	   wl_file;
typedef string wl_string;

typedef struct wl_fixed {
	s32 Whole;
	u08 Fraction;
} wl_fixed;

typedef struct wl_array {
	wl_uint					 Size;
	const wl_uint * nullable Data;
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
	alignas(32) const string Name;
	const u32 MaxVersion;

	const u16 BuiltinCount;
	const u16 RequestCount;
	const u16 EventCount;

	const wl_interface_method * const Requests;
	const wl_interface_method * const Events;

	void (* const * const VTable)(void);
} wl_interface;

struct wl_queue;
typedef bool (*wl_queue_Next)(struct wl_queue *This, s32 Timeout);
typedef bool (*wl_queue_Sync)(struct wl_queue *This, s32 Timeout);
typedef void (*wl_queue_Merge)(struct wl_queue *This, struct wl_queue *Dest);
typedef void (*wl_queue_Free)(struct wl_queue *This);

typedef struct wl_queue {
	const wl_queue_Next	 Next;
	const wl_queue_Sync	 Sync;
	const wl_queue_Merge Merge;
	const wl_queue_Free	 Free;
} wl_queue;

api(wayland) wl_fixed WlFixed(s32 Whole, u08 Fraction);
api(wayland) r64 WlFixedToR64(wl_fixed Fixed);
api(wayland) wl_fixed WlFixedFromR64(r64 Value);

api(wayland) wl_array WlArray(wl_uint Size, void *Data);
api(wayland) wl_array WlArrayClone(heap *Heap, wl_array Array);
api(wayland) void WlArrayFree(wl_array Array);

api(wayland) wl_object *WlObjectBase(const wl_object *WlObject);
