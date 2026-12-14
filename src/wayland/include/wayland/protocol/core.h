/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "../../../wire/macro.h"

#include <platform/linux.h>
#include <shared.h>
#include <util/intrin.h>
#include <util/memory.h>
#include <util/string.h>

#undef WL_BUILTINS
#define WL_BUILTINS(Btn, C)                                                  \
	Btn(O(C, CreateShim), N(WL_THIS), {                                      \
		if (!This) return nullptr;                                           \
		object *Shim = CreateShimObject(ToObject((const wl_object *) This)); \
		return Shim ? (WL_TYPEC(C) *) &Shim->Wl : nullptr;                   \
	})                                                                       \
	Btn(D(C, LinkQueue), D(, WL_QUEUE, true), {                              \
		if (!This) return;                                                   \
		LinkObjectQueue(                                                     \
			ToObjectMut((wl_object *) This),                                 \
			WlQueue ? ToQueue(WlQueue) : nullptr                             \
		);                                                                   \
	})                                                                       \
	Btn(D(C, Free), {                                                        \
		if (!This) return;                                                   \
		DestroyObject(ToObjectMut((wl_object *) This), false);               \
	})

// FUTURE: Expose manual poll

#define WL_DISPLAY(Def, Btn, Req, Evt, C)                                      \
	Def(WlDisplay, wl_display)                                                 \
	Btn(O(C, IsConnected, bool), {                                             \
		if (!This) return false;                                               \
		return IsConnected(ObjectClient(ToObject((const wl_object *) This)));  \
	})                                                                         \
	Btn(O(C, Disconnect), {                                                    \
		if (!This) return;                                                     \
		Disconnect(ObjectClient(ToObject((const wl_object *) This)));          \
	})                                                                         \
	Btn(O(C, CreateQueue), N(WL_QUEUE), {                                      \
		if (!This) return nullptr;                                             \
		queue *Queue =                                                         \
			CreateQueue(ObjectClient(ToObject((const wl_object *) This)));     \
		return Queue ? &Queue->Wl : nullptr;                                   \
	})                                                                         \
	Btn(O(C, Sync, bool), I(Timeout), {                                        \
		if (!This) return false;                                               \
		client	   *Client = ObjectClient(ToObject((const wl_object *) This)); \
		wl_display *Shim   = This->CreateShim(This);                           \
		if (!Shim) return false;                                               \
		wl_queue *WlQueue = Shim->CreateQueue(Shim);                           \
		queue	 *Queue	  = ToQueue(WlQueue);                                  \
		Shim->LinkQueue(Shim, WlQueue);                                        \
                                                                               \
		wl_callback *WlCallback = Shim->Do->Sync(Shim);                        \
		if (!WlCallback) {                                                     \
			Shim->Free(Shim);                                                  \
			WlQueue->Free(WlQueue);                                            \
			return false;                                                      \
		}                                                                      \
		bool Done			 = false;                                          \
		WlCallback->UserData = &Done;                                          \
		AtomicStore(&WlCallback->On->Done, DisplaySyncDone);                   \
                                                                               \
		timeout Start = StartTimeout(Timeout);                                 \
		if (Flush(Client, Start))                                              \
			while (!Done && IsConnected(Client) && NextEvent(Queue, Start));   \
                                                                               \
		if (!Done) WlCallback->Free(WlCallback);                               \
		Shim->Free(Shim);                                                      \
		WlQueue->Free(WlQueue);                                                \
		return Done;                                                           \
	})                                                                         \
	Btn(O(C, Flush, bool), I(Timeout), {                                       \
		if (!This) return false;                                               \
		return Flush(                                                          \
			ObjectClient(ToObject((const wl_object *) This)),                  \
			StartTimeout(Timeout)                                              \
		);                                                                     \
	})                                                                         \
	Btn(O(C, ClientError, wl_client_error), {                                  \
		if (!This) return WL_CLIENT_ERROR_NONE;                                \
		return AtomicFetch(                                                    \
			&ObjectClient(ToObject((const wl_object *) This))->ClientError     \
		);                                                                     \
	})                                                                         \
	Btn(O(C, OnClientError), U(Callback, wl_client_error_callback), {          \
		if (!This) return;                                                     \
		AtomicStore(                                                           \
			&ObjectClient(ToObject((const wl_object *) This))->HandleError,    \
			Callback                                                           \
		);                                                                     \
	})                                                                         \
	Btn(O(C, MaskDebug), U(Mask, wl_debug_kind), {                             \
		if (!This) return;                                                     \
		AtomicStore(                                                           \
			&ObjectClient(ToObject((const wl_object *) This))->DebugMask,      \
			Mask                                                               \
		);                                                                     \
	})                                                                         \
	Btn(O(C, OnDebug), U(Callback, wl_debug_callback), {                       \
		if (!This) return;                                                     \
		AtomicStore(                                                           \
			&ObjectClient(ToObject((const wl_object *) This))->HandleDebug,    \
			Callback                                                           \
		);                                                                     \
	})                                                                         \
	Req(O(C, Sync), N(WL_CALLBACK))                                            \
	Req(O(C, GetRegistry), N(WL_REGISTRY))                                     \
	Evt(O(C, Error), O(, WL_OBJECT, TRUE), U(Code), S(Message))                \
	Evt(O(C, DeleteId), U(Id))

typedef enum wl_display_error : u32 {
	WL_DISPLAY_ERROR_INVALID_OBJECT = 0,
	WL_DISPLAY_ERROR_INVALID_METHOD = 1,
	WL_DISPLAY_ERROR_NO_MEMORY		= 2,
	WL_DISPLAY_ERROR_IMPLEMENTATION = 3,
} wl_display_error;

// TODO: Builtins for error strings

#define WL_REGISTRY(Def, Btn, Req, Evt, C)                    \
	Def(WlRegistry, wl_registry, WL_DISPLAY)                  \
	Btn(O(C, FindInterface, const wl_interface *), S(Name), { \
		if (!This) return nullptr;                            \
		return FindInterface(                                 \
			ObjectClient(ToObject((const wl_object *) This)), \
			Name                                              \
		);                                                    \
	})                                                        \
	Btn(O(C, Register), O(WL_INTERFACE), {                    \
		if (!This || !WlInterface) return;                    \
		RegisterInterface(                                    \
			ObjectClient(ToObject((const wl_object *) This)), \
			WlInterface                                       \
		);                                                    \
	})                                                        \
	Req(O(C, Bind), U(Name), N(WL_OBJECT))                    \
	Evt(O(C, Global), U(Name), S(Interface), U(Version))      \
	Evt(O(C, GlobalRemove), U(Name))

#define WL_CALLBACK(Def, Btn, Req, Evt, C) \
	Def(WlCallback, wl_callback)           \
	Evt(D(C, Done), U(CallbackData))

#define WL_COMPOSITOR(Def, Btn, Req, Evt, C)      \
	Def(WlCompositor, wl_compositor, WL_REGISTRY) \
	Req(O(C, CreateSurface), N(WL_SURFACE))       \
	Req(O(C, CreateRegion), N(WL_REGION))         \
	Req(D(C, Release, 7))

#define WL_SHM_POOL(Def, Btn, Req, Evt, C) \
	Def(WlShmPool, wl_shm_pool, WL_SHM)    \
	Req(O(C, CreateBuffer),                \
		N(WL_BUFFER),                      \
		I(Offset),                         \
		I(Width),                          \
		I(Height),                         \
		I(Stride),                         \
		U(Format, wl_shm_format))          \
	Req(D(C, Destroy))                     \
	Req(O(C, Resize), I(Size))

typedef enum wl_shm_pool_error : u32 {
	WL_SHM_POOL_ERROR_INVALID_FORMAT = 0,  // v3
	WL_SHM_POOL_ERROR_INVALID_STRIDE = 1,  // v3
} wl_shm_pool_error;

#define WL_SHM(Def, Btn, Req, Evt, C)                     \
	Def(WlShm, wl_shm, WL_REGISTRY, 3)                    \
	Req(O(C, CreatePool), N(WL_SHM_POOL), F(Fd), I(Size)) \
	Req(D(C, Release, 2))                                 \
	Evt(O(C, Format), U(Format, wl_shm_format))

typedef enum wl_shm_error : u32 {
	WL_SHM_ERROR_INVALID_FORMAT			 = 0,  // v1-v2
	WL_SHM_ERROR_INVALID_STRIDE			 = 1,
	WL_SHM_ERROR_INVALID_FILE_DESCRIPTOR = 2,
} wl_shm_error;

typedef enum wl_shm_format : u32 {
	// clang-format off
	WL_SHM_FORMAT_ARGB8888			   = 0,           // 32-bit ARGB format, [31:0] A:R:G:B 8:8:8:8 little endian
	WL_SHM_FORMAT_XRGB8888			   = 1,           // 32-bit RGB format, [31:0] x:R:G:B 8:8:8:8 little endian
	WL_SHM_FORMAT_C8				   = 0x20203843,  // 8-bit color index format, [7:0] C
	WL_SHM_FORMAT_RGB332			   = 0x38424752,  // 8-bit RGB format, [7:0] R:G:B 3:3:2
	WL_SHM_FORMAT_BGR233			   = 0x38524742,  // 8-bit BGR format, [7:0] B:G:R 2:3:3
	WL_SHM_FORMAT_XRGB4444			   = 0x32315258,  // 16-bit xRGB format, [15:0] x:R:G:B 4:4:4:4 little endian
	WL_SHM_FORMAT_XBGR4444			   = 0x32314258,  // 16-bit xBGR format, [15:0] x:B:G:R 4:4:4:4 little endian
	WL_SHM_FORMAT_RGBX4444			   = 0x32315852,  // 16-bit RGBx format, [15:0] R:G:B:x 4:4:4:4 little endian
	WL_SHM_FORMAT_BGRX4444			   = 0x32315842,  // 16-bit BGRx format, [15:0] B:G:R:x 4:4:4:4 little endian
	WL_SHM_FORMAT_ARGB4444			   = 0x32315241,  // 16-bit ARGB format, [15:0] A:R:G:B 4:4:4:4 little endian
	WL_SHM_FORMAT_ABGR4444			   = 0x32314241,  // 16-bit ABGR format, [15:0] A:B:G:R 4:4:4:4 little endian
	WL_SHM_FORMAT_RGBA4444			   = 0x32314152,  // 16-bit RBGA format, [15:0] R:G:B:A 4:4:4:4 little endian
	WL_SHM_FORMAT_BGRA4444			   = 0x32314142,  // 16-bit BGRA format, [15:0] B:G:R:A 4:4:4:4 little endian
	WL_SHM_FORMAT_XRGB1555			   = 0x35315258,  // 16-bit xRGB format, [15:0] x:R:G:B 1:5:5:5 little endian
	WL_SHM_FORMAT_XBGR1555			   = 0x35314258,  // 16-bit xBGR 1555 format, [15:0] x:B:G:R 1:5:5:5 little endian
	WL_SHM_FORMAT_RGBX5551			   = 0x35315852,  // 16-bit RGBx 5551 format, [15:0] R:G:B:x 5:5:5:1 little endian
	WL_SHM_FORMAT_BGRX5551			   = 0x35315842,  // 16-bit BGRx 5551 format, [15:0] B:G:R:x 5:5:5:1 little endian
	WL_SHM_FORMAT_ARGB1555			   = 0x35315241,  // 16-bit ARGB 1555 format, [15:0] A:R:G:B 1:5:5:5 little endian
	WL_SHM_FORMAT_ABGR1555			   = 0x35314241,  // 16-bit ABGR 1555 format, [15:0] A:B:G:R 1:5:5:5 little endian
	WL_SHM_FORMAT_RGBA5551			   = 0x35314152,  // 16-bit RGBA 5551 format, [15:0] R:G:B:A 5:5:5:1 little endian
	WL_SHM_FORMAT_BGRA5551			   = 0x35314142,  // 16-bit BGRA 5551 format, [15:0] B:G:R:A 5:5:5:1 little endian
	WL_SHM_FORMAT_RGB565			   = 0x36314752,  // 16-bit RGB 565 format, [15:0] R:G:B 5:6:5 little endian
	WL_SHM_FORMAT_BGR565			   = 0x36314742,  // 16-bit BGR 565 format, [15:0] B:G:R 5:6:5 little endian
	WL_SHM_FORMAT_RGB888			   = 0x34324752,  // 24-bit RGB format, [23:0] R:G:B little endian
	WL_SHM_FORMAT_BGR888			   = 0x34324742,  // 24-bit BGR format, [23:0] B:G:R little endian
	WL_SHM_FORMAT_XBGR8888			   = 0x34324258,  // 32-bit xBGR format, [31:0] x:B:G:R 8:8:8:8 little endian
	WL_SHM_FORMAT_RGBX8888			   = 0x34325852,  // 32-bit RGBx format, [31:0] R:G:B:x 8:8:8:8 little endian
	WL_SHM_FORMAT_BGRX8888			   = 0x34325842,  // 32-bit BGRx format, [31:0] B:G:R:x 8:8:8:8 little endian
	WL_SHM_FORMAT_ABGR8888			   = 0x34324241,  // 32-bit ABGR format, [31:0] A:B:G:R 8:8:8:8 little endian
	WL_SHM_FORMAT_RGBA8888			   = 0x34324152,  // 32-bit RGBA format, [31:0] R:G:B:A 8:8:8:8 little endian
	WL_SHM_FORMAT_BGRA8888			   = 0x34324142,  // 32-bit BGRA format, [31:0] B:G:R:A 8:8:8:8 little endian
	WL_SHM_FORMAT_XRGB2101010		   = 0x30335258,  // 32-bit xRGB format, [31:0] x:R:G:B 2:10:10:10 little endian
	WL_SHM_FORMAT_XBGR2101010		   = 0x30334258,  // 32-bit xBGR format, [31:0] x:B:G:R 2:10:10:10 little endian
	WL_SHM_FORMAT_RGBX1010102		   = 0x30335852,  // 32-bit RGBx format, [31:0] R:G:B:x 10:10:10:2 little endian
	WL_SHM_FORMAT_BGRX1010102		   = 0x30335842,  // 32-bit BGRx format, [31:0] B:G:R:x 10:10:10:2 little endian
	WL_SHM_FORMAT_ARGB2101010		   = 0x30335241,  // 32-bit ARGB format, [31:0] A:R:G:B 2:10:10:10 little endian
	WL_SHM_FORMAT_ABGR2101010		   = 0x30334241,  // 32-bit ABGR format, [31:0] A:B:G:R 2:10:10:10 little endian
	WL_SHM_FORMAT_RGBA1010102		   = 0x30334152,  // 32-bit RGBA format, [31:0] R:G:B:A 10:10:10:2 little endian
	WL_SHM_FORMAT_BGRA1010102		   = 0x30334142,  // 32-bit BGRA format, [31:0] B:G:R:A 10:10:10:2 little endian
	WL_SHM_FORMAT_YUYV				   = 0x56595559,  // packed YCbCr format, [31:0] Cr0:Y1:Cb0:Y0 8:8:8:8 little endian
	WL_SHM_FORMAT_YVYU				   = 0x55595659,  // packed YCbCr format, [31:0] Cb0:Y1:Cr0:Y0 8:8:8:8 little endian
	WL_SHM_FORMAT_UYVY				   = 0x59565955,  // packed YCbCr format, [31:0] Y1:Cr0:Y0:Cb0 8:8:8:8 little endian
	WL_SHM_FORMAT_VYUY				   = 0x59555956,  // packed YCbCr format, [31:0] Y1:Cb0:Y0:Cr0 8:8:8:8 little endian
	WL_SHM_FORMAT_AYUV				   = 0x56555941,  // packed AYCbCr format, [31:0] A:Y:Cb:Cr 8:8:8:8 little endian
	WL_SHM_FORMAT_NV12				   = 0x3231564e,  // 2 plane YCbCr Cr:Cb format, 2x2 subsampled Cr:Cb plane
	WL_SHM_FORMAT_NV21				   = 0x3132564e,  // 2 plane YCbCr Cb:Cr format, 2x2 subsampled Cb:Cr plane
	WL_SHM_FORMAT_NV16				   = 0x3631564e,  // 2 plane YCbCr Cr:Cb format, 2x1 subsampled Cr:Cb plane
	WL_SHM_FORMAT_NV61				   = 0x3136564e,  // 2 plane YCbCr Cb:Cr format, 2x1 subsampled Cb:Cr plane
	WL_SHM_FORMAT_YUV410			   = 0x39565559,  // 3 plane YCbCr format, 4x4 subsampled Cb (1) and Cr (2) planes
	WL_SHM_FORMAT_YVU410			   = 0x39555659,  // 3 plane YCbCr format, 4x4 subsampled Cr (1) and Cb (2) planes
	WL_SHM_FORMAT_YUV411			   = 0x31315559,  // 3 plane YCbCr format, 4x1 subsampled Cb (1) and Cr (2) planes
	WL_SHM_FORMAT_YVU411			   = 0x31315659,  // 3 plane YCbCr format, 4x1 subsampled Cr (1) and Cb (2) planes
	WL_SHM_FORMAT_YUV420			   = 0x32315559,  // 3 plane YCbCr format, 2x2 subsampled Cb (1) and Cr (2) planes
	WL_SHM_FORMAT_YVU420			   = 0x32315659,  // 3 plane YCbCr format, 2x2 subsampled Cr (1) and Cb (2) planes
	WL_SHM_FORMAT_YUV422			   = 0x36315559,  // 3 plane YCbCr format, 2x1 subsampled Cb (1) and Cr (2) planes
	WL_SHM_FORMAT_YVU422			   = 0x36315659,  // 3 plane YCbCr format, 2x1 subsampled Cr (1) and Cb (2) planes
	WL_SHM_FORMAT_YUV444			   = 0x34325559,  // 3 plane YCbCr format, non-subsampled Cb (1) and Cr (2) planes
	WL_SHM_FORMAT_YVU444			   = 0x34325659,  // 3 plane YCbCr format, non-subsampled Cr (1) and Cb (2) planes
	WL_SHM_FORMAT_R8				   = 0x20203852,  // [7:0] R
	WL_SHM_FORMAT_R16				   = 0x20363152,  // [15:0] R little endian
	WL_SHM_FORMAT_RG88				   = 0x38384752,  // [15:0] R:G 8:8 little endian
	WL_SHM_FORMAT_GR88				   = 0x38385247,  // [15:0] G:R 8:8 little endian
	WL_SHM_FORMAT_RG1616			   = 0x32334752,  // [31:0] R:G 16:16 little endian
	WL_SHM_FORMAT_GR1616			   = 0x32335247,  // [31:0] G:R 16:16 little endian
	WL_SHM_FORMAT_XRGB16161616F		   = 0x48345258,  // [63:0] x:R:G:B 16:16:16:16 little endian
	WL_SHM_FORMAT_XBGR16161616F		   = 0x48344258,  // [63:0] x:B:G:R 16:16:16:16 little endian
	WL_SHM_FORMAT_ARGB16161616F		   = 0x48345241,  // [63:0] A:R:G:B 16:16:16:16 little endian
	WL_SHM_FORMAT_ABGR16161616F		   = 0x48344241,  // [63:0] A:B:G:R 16:16:16:16 little endian
	WL_SHM_FORMAT_XYUV8888			   = 0x56555958,  // [31:0] X:Y:Cb:Cr 8:8:8:8 little endian
	WL_SHM_FORMAT_VUY888			   = 0x34325556,  // [23:0] Cr:Cb:Y 8:8:8 little endian
	WL_SHM_FORMAT_VUY101010			   = 0x30335556,  // Y followed by U then V, 10:10:10. Non-linear modifier only
	WL_SHM_FORMAT_Y210				   = 0x30313259,  // [63:0] Cr0:0:Y1:0:Cb0:0:Y0:0 10:6:10:6:10:6:10:6 little endian per 2 Y pixels
	WL_SHM_FORMAT_Y212				   = 0x32313259,  // [63:0] Cr0:0:Y1:0:Cb0:0:Y0:0 12:4:12:4:12:4:12:4 little endian per 2 Y pixels
	WL_SHM_FORMAT_Y216				   = 0x36313259,  // [63:0] Cr0:Y1:Cb0:Y0 16:16:16:16 little endian per 2 Y pixels
	WL_SHM_FORMAT_Y410				   = 0x30313459,  // [31:0] A:Cr:Y:Cb 2:10:10:10 little endian
	WL_SHM_FORMAT_Y412				   = 0x32313459,  // [63:0] A:0:Cr:0:Y:0:Cb:0 12:4:12:4:12:4:12:4 little endian
	WL_SHM_FORMAT_Y416				   = 0x36313459,  // [63:0] A:Cr:Y:Cb 16:16:16:16 little endian
	WL_SHM_FORMAT_XVYU2101010		   = 0x30335658,  // [31:0] X:Cr:Y:Cb 2:10:10:10 little endian
	WL_SHM_FORMAT_XVYU12_16161616	   = 0x36335658,  // [63:0] X:0:Cr:0:Y:0:Cb:0 12:4:12:4:12:4:12:4 little endian
	WL_SHM_FORMAT_XVYU16161616		   = 0x38345658,  // [63:0] X:Cr:Y:Cb 16:16:16:16 little endian
	WL_SHM_FORMAT_Y0L0				   = 0x304c3059,  // [63:0] A3:A2:Y3:0:Cr0:0:Y2:0:A1:A0:Y1:0:Cb0:0:Y0:0 1:1:8:2:8:2:8:2:1:1:8:2:8:2:8:2 little endian
	WL_SHM_FORMAT_X0L0				   = 0x304c3058,  // [63:0] X3:X2:Y3:0:Cr0:0:Y2:0:X1:X0:Y1:0:Cb0:0:Y0:0 1:1:8:2:8:2:8:2:1:1:8:2:8:2:8:2 little endian
	WL_SHM_FORMAT_Y0L2				   = 0x324c3059,  // [63:0] A3:A2:Y3:Cr0:Y2:A1:A0:Y1:Cb0:Y0 1:1:10:10:10:1:1:10:10:10 little endian
	WL_SHM_FORMAT_X0L2				   = 0x324c3058,  // [63:0] X3:X2:Y3:Cr0:Y2:X1:X0:Y1:Cb0:Y0 1:1:10:10:10:1:1:10:10:10 little endian
	WL_SHM_FORMAT_YUV420_8BIT		   = 0x38305559,
	WL_SHM_FORMAT_YUV420_10BIT		   = 0x30315559,
	WL_SHM_FORMAT_XRGB8888_A8		   = 0x38415258,
	WL_SHM_FORMAT_XBGR8888_A8		   = 0x38414258,
	WL_SHM_FORMAT_RGBX8888_A8		   = 0x38415852,
	WL_SHM_FORMAT_BGRX8888_A8		   = 0x38415842,
	WL_SHM_FORMAT_RGB888_A8			   = 0x38413852,
	WL_SHM_FORMAT_BGR888_A8			   = 0x38413842,
	WL_SHM_FORMAT_RGB565_A8			   = 0x38413552,
	WL_SHM_FORMAT_BGR565_A8			   = 0x38413542,
	WL_SHM_FORMAT_NV24				   = 0x3432564e,  // non-subsampled Cr:Cb plane
	WL_SHM_FORMAT_NV42				   = 0x3234564e,  // non-subsampled Cb:Cr plane
	WL_SHM_FORMAT_P210				   = 0x30313250,  // 2x1 subsampled Cr:Cb plane, 10 bit per channel
	WL_SHM_FORMAT_P010				   = 0x30313050,  // 2x2 subsampled Cr:Cb plane 10 bits per channel
	WL_SHM_FORMAT_P012				   = 0x32313050,  // 2x2 subsampled Cr:Cb plane 12 bits per channel
	WL_SHM_FORMAT_P016				   = 0x36313050,  // 2x2 subsampled Cr:Cb plane 16 bits per channel
	WL_SHM_FORMAT_AXBXGXRX106106106106 = 0x30314241,  // [63:0] A:x:B:x:G:x:R:x 10:6:10:6:10:6:10:6 little endian
	WL_SHM_FORMAT_NV15				   = 0x3531564e,  // 2x2 subsampled Cr:Cb plane
	WL_SHM_FORMAT_Q410				   = 0x30313451,
	WL_SHM_FORMAT_Q401				   = 0x31303451,
	WL_SHM_FORMAT_XRGB16161616		   = 0x38345258,  // [63:0] x:R:G:B 16:16:16:16 little endian
	WL_SHM_FORMAT_XBGR16161616		   = 0x38344258,  // [63:0] x:B:G:R 16:16:16:16 little endian
	WL_SHM_FORMAT_ARGB16161616		   = 0x38345241,  // [63:0] A:R:G:B 16:16:16:16 little endian
	WL_SHM_FORMAT_ABGR16161616		   = 0x38344241,  // [63:0] A:B:G:R 16:16:16:16 little endian
	WL_SHM_FORMAT_C1				   = 0x20203143,  // [7:0] C0:C1:C2:C3:C4:C5:C6:C7 1:1:1:1:1:1:1:1 eight pixels/byte
	WL_SHM_FORMAT_C2				   = 0x20203243,  // [7:0] C0:C1:C2:C3 2:2:2:2 four pixels/byte
	WL_SHM_FORMAT_C4				   = 0x20203443,  // [7:0] C0:C1 4:4 two pixels/byte
	WL_SHM_FORMAT_D1				   = 0x20203144,  // [7:0] D0:D1:D2:D3:D4:D5:D6:D7 1:1:1:1:1:1:1:1 eight pixels/byte
	WL_SHM_FORMAT_D2				   = 0x20203244,  // [7:0] D0:D1:D2:D3 2:2:2:2 four pixels/byte
	WL_SHM_FORMAT_D4				   = 0x20203444,  // [7:0] D0:D1 4:4 two pixels/byte
	WL_SHM_FORMAT_D8				   = 0x20203844,  // [7:0] D
	WL_SHM_FORMAT_R1				   = 0x20203152,  // [7:0] R0:R1:R2:R3:R4:R5:R6:R7 1:1:1:1:1:1:1:1 eight pixels/byte
	WL_SHM_FORMAT_R2				   = 0x20203252,  // [7:0] R0:R1:R2:R3 2:2:2:2 four pixels/byte
	WL_SHM_FORMAT_R4				   = 0x20203452,  // [7:0] R0:R1 4:4 two pixels/byte
	WL_SHM_FORMAT_R10				   = 0x20303152,  // [15:0] x:R 6:10 little endian
	WL_SHM_FORMAT_R12				   = 0x20323152,  // [15:0] x:R 4:12 little endian
	WL_SHM_FORMAT_AVUY8888			   = 0x59555641,  // [31:0] A:Cr:Cb:Y 8:8:8:8 little endian
	WL_SHM_FORMAT_XVUY8888			   = 0x59555658,  // [31:0] X:Cr:Cb:Y 8:8:8:8 little endian
	WL_SHM_FORMAT_P030				   = 0x30333050,  // 2x2 subsampled Cr:Cb plane 10 bits per channel packed
	WL_SHM_FORMAT_RGB161616			   = 0x38344752,  // [47:0] R:G:B 16:16:16 little endian
	WL_SHM_FORMAT_BGR161616			   = 0x38344742,  // [47:0] B:G:R 16:16:16 little endian
	WL_SHM_FORMAT_R16F				   = 0x48202052,  // [15:0] R 16 little endian
	WL_SHM_FORMAT_GR1616F			   = 0x48205247,  // [31:0] G:R 16:16 little endian
	WL_SHM_FORMAT_BGR161616F		   = 0x48524742,  // [47:0] B:G:R 16:16:16 little endian
	WL_SHM_FORMAT_R32F				   = 0x46202052,  // [31:0] R 32 little endian
	WL_SHM_FORMAT_GR3232F			   = 0x46205247,  // [63:0] G:R 32:32 little endian
	WL_SHM_FORMAT_BGR323232F		   = 0x46524742,  // [95:0] B:G:R 32:32:32 little endian
	WL_SHM_FORMAT_ABGR32323232F		   = 0x46384241,  // [127:0] A:B:G:R 32:32:32:32 little endian
	WL_SHM_FORMAT_NV20				   = 0x3032564e,  // 2x1 subsampled Cr:Cb plane
	WL_SHM_FORMAT_NV30				   = 0x3033564e,  // non-subsampled Cr:Cb plane
	WL_SHM_FORMAT_S010				   = 0x30313053,  // 2x2 subsampled Cb (1) and Cr (2) planes 10 bits per channel
	WL_SHM_FORMAT_S210				   = 0x30313253,  // 2x1 subsampled Cb (1) and Cr (2) planes 10 bits per channel
	WL_SHM_FORMAT_S410				   = 0x30313453,  // non-subsampled Cb (1) and Cr (2) planes 10 bits per channel
	WL_SHM_FORMAT_S012				   = 0x32313053,  // 2x2 subsampled Cb (1) and Cr (2) planes 12 bits per channel
	WL_SHM_FORMAT_S212				   = 0x32313253,  // 2x1 subsampled Cb (1) and Cr (2) planes 12 bits per channel
	WL_SHM_FORMAT_S412				   = 0x32313453,  // non-subsampled Cb (1) and Cr (2) planes 12 bits per channel
	WL_SHM_FORMAT_S016				   = 0x36313053,  // 2x2 subsampled Cb (1) and Cr (2) planes 16 bits per channel
	WL_SHM_FORMAT_S216				   = 0x36313253,  // 2x1 subsampled Cb (1) and Cr (2) planes 16 bits per channel
	WL_SHM_FORMAT_S416				   = 0x36313453,  // non-subsampled Cb (1) and Cr (2) planes 16 bits per channel
	WL_SHM_FORMAT_XVUY2101010		   = 0x30335958,  // [31:0] x:Cr:Cb:Y 2:10:10:10 little endian
	WL_SHM_FORMAT_P230				   = 0x30333250,  // 2x1 subsampled Cr:Cb plane 10 bits per channel packed
	WL_SHM_FORMAT_T430				   = 0x30333454,
	WL_SHM_FORMAT_Y8				   = 0x59455247,  // 8-bit Y-only
	WL_SHM_FORMAT_XYYY2101010		   = 0x34415059,  // [31:0] x:Y2:Y1:Y0 2:10:10:10 little endian
	// clang-format on
} wl_shm_format;

#define WL_BUFFER(Def, Btn, Req, Evt, C) \
	Def(WlBuffer, wl_buffer)             \
	Req(D(C, Destroy))                   \
	Evt(O(C, Release))

#define WL_DATA_OFFER(Def, Btn, Req, Evt, C)                              \
	Def(WlDataOffer, wl_data_offer, WL_DATA_DEVICE)                       \
	Req(O(C, Accept), U(Serial), S(MimeType, true))                       \
	Req(O(C, Receive), S(MimeType), F(Fd))                                \
	Req(D(C, Destroy))                                                    \
	Req(O(C, Finish, 3))                                                  \
	Req(O(C, SetActions, 3),                                              \
		U(DndActions, wl_data_device_manager_dnd_action),                 \
		U(PreferredAction, wl_data_device_manager_dnd_action))            \
	Evt(O(C, Offer), S(MimeType))                                         \
	Evt(O(C, SourceActions, 3),                                           \
		U(SourceActions, wl_data_device_manager_dnd_action))              \
	Evt(O(C, Action, 3), U(DndAction, wl_data_device_manager_dnd_action))

typedef enum wl_data_offer_error : u32 {
	WL_DATA_OFFER_ERROR_INVALID_FINISH		= 0,
	WL_DATA_OFFER_ERROR_INVALID_ACTION_MASK = 1,
	WL_DATA_OFFER_ERROR_INVALID_ACTION		= 2,
	WL_DATA_OFFER_ERROR_INVALID_OFFER		= 3,
} wl_data_offer_error;

#define WL_DATA_SOURCE(Def, Btn, Req, Evt, C)                                  \
	Def(WlDataSource, wl_data_source, WL_DATA_DEVICE_MANAGER)                  \
	Req(O(C, Offer), S(MimeType))                                              \
	Req(D(C, Destroy))                                                         \
	Req(O(C, SetActions, 3), U(DndActions, wl_data_device_manager_dnd_action)) \
	Evt(O(C, Target), S(MimeType, true))                                       \
	Evt(O(C, Send), S(MimeType), F(Fd))                                        \
	Evt(O(C, Cancelled, 3))                                                    \
	Evt(O(C, DndDropPerformed, 3))                                             \
	Evt(O(C, DndFinished, 3))                                                  \
	Evt(O(C, Action, 3), U(DndAction, wl_data_device_manager_dnd_action))

typedef enum wl_data_source_error : u32 {
	WL_DATA_SOURCE_ERROR_INVALID_ACTION_MASK = 0,
	WL_DATA_SOURCE_ERROR_INVALID_SOURCE		 = 1,
} wl_data_source_error;

#define WL_DATA_DEVICE(Def, Btn, Req, Evt, C)                     \
	Def(WlDataDevice, wl_data_device, WL_DATA_DEVICE_MANAGER)     \
	Req(O(C, StartDrag),                                          \
		O(, WL_DATA_SOURCE, true),                                \
		O(Origin, WL_SURFACE),                                    \
		O(Icon, WL_SURFACE, true),                                \
		U(Serial))                                                \
	Req(O(C, SetSelection), O(, WL_DATA_SOURCE, true), U(Serial)) \
	Req(D(C, Release, 2))                                         \
	Evt(O(C, DataOffer), N(WL_DATA_OFFER))                        \
	Evt(O(C, Enter),                                              \
		U(Serial),                                                \
		O(WL_SURFACE),                                            \
		R(X),                                                     \
		R(Y),                                                     \
		O(, WL_DATA_OFFER, true))                                 \
	Evt(O(C, Leave))                                              \
	Evt(O(C, Motion), U(Time), R(X), R(Y))                        \
	Evt(O(C, Drop))                                               \
	Evt(O(C, Selection), O(, WL_DATA_OFFER, true))

typedef enum wl_data_device_error : u32 {
	WL_DATA_DEVICE_ERROR_ROLE		 = 0,
	WL_DATA_DEVICE_ERROR_USED_SOURCE = 1,
} wl_data_device_error;

#define WL_DATA_DEVICE_MANAGER(Def, Btn, Req, Evt, C)                \
	Def(WlDataDeviceManager, wl_data_device_manager, WL_REGISTRY, 4) \
	Req(O(C, CreateDataSource), N(WL_DATA_SOURCE))                   \
	Req(O(C, GetDataDevice), N(WL_DATA_DEVICE), O(WL_SEAT))          \
	Req(D(C, Release, 4))

typedef enum wl_data_device_manager_dnd_action : u32 {
	WL_DATA_DEVICE_MANAGER_DND_ACTION_NONE = 0x0,  // v3
	WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY = 0x1,  // v3
	WL_DATA_DEVICE_MANAGER_DND_ACTION_MOVE = 0x2,  // v3
	WL_DATA_DEVICE_MANAGER_DND_ACTION_ASK  = 0x4,  // v3
} wl_data_device_manager_dnd_action;

#define WL_SHELL(Def, Btn, Req, Evt, C)                              \
	Def(WlShell, wl_shell, WL_REGISTRY, , "use xdg_wm_base instead") \
	Req(O(C, GetShellSurface), N(WL_SHELL_SURFACE), O(WL_SURFACE))

typedef enum wl_shell_error : u32 {
	WL_SHELL_ERROR_ROLE = 0,
} wl_shell_error;

#define WL_SHELL_SURFACE(Def, Btn, Req, Evt, C)        \
	Def(WlShellSurface,                                \
		wl_shell_surface,                              \
		WL_SHELL,                                      \
		,                                              \
		"use xdg_surface instead")                     \
	Req(O(C, Pong), U(Serial))                         \
	Req(O(C, Move), O(WL_SEAT), U(Serial))             \
	Req(O(C, Resize),                                  \
		O(WL_SEAT),                                    \
		U(Serial),                                     \
		U(Edges, wl_shell_surface_resize))             \
	Req(O(C, SetToplevel))                             \
	Req(O(C, SetTransient),                            \
		O(Parent, WL_SURFACE),                         \
		I(X),                                          \
		I(Y),                                          \
		U(Flags, wl_shell_surface_transient))          \
	Req(O(C, SetFullscreen),                           \
		U(Method, wl_shell_surface_fullscreen_method), \
		U(Framerate),                                  \
		O(, WL_OUTPUT, true))                          \
	Req(O(C, SetPopup),                                \
		O(WL_SEAT),                                    \
		U(Serial),                                     \
		O(Parent, WL_SURFACE),                         \
		I(X),                                          \
		I(Y),                                          \
		U(Flags, wl_shell_surface_transient))          \
	Req(O(C, SetMaximized), O(, WL_OUTPUT, true))      \
	Req(O(C, SetTitle), S(Title))                      \
	Req(O(C, SetClass), S(Class))                      \
	Evt(O(C, Ping), U(Serial))                         \
	Evt(O(C, Configure),                               \
		U(Edges, wl_shell_surface_resize),             \
		I(Width),                                      \
		I(Height))                                     \
	Evt(O(C, PopupDone))

typedef enum wl_shell_surface_resize : u32 {
	WL_SHELL_SURFACE_RESIZE_NONE		 = 0,
	WL_SHELL_SURFACE_RESIZE_TOP			 = 1,
	WL_SHELL_SURFACE_RESIZE_BOTTOM		 = 2,
	WL_SHELL_SURFACE_RESIZE_LEFT		 = 4,
	WL_SHELL_SURFACE_RESIZE_TOP_LEFT	 = 5,
	WL_SHELL_SURFACE_RESIZE_BOTTOM_LEFT	 = 6,
	WL_SHELL_SURFACE_RESIZE_RIGHT		 = 8,
	WL_SHELL_SURFACE_RESIZE_TOP_RIGHT	 = 9,
	WL_SHELL_SURFACE_RESIZE_BOTTOM_RIGHT = 10,
} wl_shell_surface_resize;

typedef enum wl_shell_surface_transient : u32 {
	WL_SHELL_SURFACE_TRANSIENT_INACTIVE = 0x1,
} wl_shell_surface_transient;

typedef enum wl_shell_surface_fullscreen_method : u32 {
	WL_SHELL_SURFACE_FULLSCREEN_METHOD_DEFAULT = 0,
	WL_SHELL_SURFACE_FULLSCREEN_METHOD_SCALE   = 1,
	WL_SHELL_SURFACE_FULLSCREEN_METHOD_DRIVER  = 2,
	WL_SHELL_SURFACE_FULLSCREEN_METHOD_FILL	   = 3,
} wl_shell_surface_fullscreen_method;

#define WL_SURFACE(Def, Btn, Req, Evt, C)                                     \
	Def(WlSurface, wl_surface, WL_COMPOSITOR)                                 \
	Req(D(C, Destroy))                                                        \
	Req(O(C, Attach), O(, WL_BUFFER, true), I(X), I(Y))                       \
	Req(O(C, Damage), I(X), I(Y), I(Width), I(Height))                        \
	Req(O(C, Frame), N(WL_CALLBACK))                                          \
	Req(O(C, SetOpaqueRegion), O(, WL_REGION, true))                          \
	Req(O(C, SetInputRegion), O(, WL_REGION, true))                           \
	Req(O(C, Commit))                                                         \
	Req(O(C, SetBufferTransform, 2), I(Transform, wl_output_transform))       \
	Req(O(C, SetBufferScale, 3), I(Scale))                                    \
	Req(O(C, DamageBuffer, 4), I(X), I(Y), I(Width), I(Height))               \
	Req(O(C, Offset, 5), I(X), I(Y))                                          \
	Req(O(C, GetRelease, 7), N(WL_CALLBACK))                                  \
	Evt(O(C, Enter), O(WL_OUTPUT))                                            \
	Evt(O(C, Leave), O(WL_OUTPUT))                                            \
	Evt(O(C, PreferredBufferScale, 6), I(Factor))                             \
	Evt(O(C, PreferredBufferTransform, 6), U(Transform, wl_output_transform))

typedef enum wl_surface_error : u32 {
	WL_SURFACE_ERROR_INVALID_SCALE		 = 0,
	WL_SURFACE_ERROR_INVALID_TRANSFORM	 = 1,
	WL_SURFACE_ERROR_INVALID_SIZE		 = 2,
	WL_SURFACE_ERROR_INVALID_OFFSET		 = 3,
	WL_SURFACE_ERROR_DEFUNCT_ROLE_OBJECT = 4,
	WL_SURFACE_ERROR_NO_BUFFER			 = 5,
} wl_surface_error;

#define WL_SEAT(Def, Btn, Req, Evt, C)                          \
	Def(WlSeat, wl_seat, WL_REGISTRY, 11)                       \
	Req(O(C, GetPointer), N(WL_POINTER))                        \
	Req(O(C, GetKeyboard), N(WL_KEYBOARD))                      \
	Req(O(C, GetTouch), N(WL_TOUCH))                            \
	Req(D(C, Release, 5))                                       \
	Evt(O(C, Capabilities), U(Capabilites, wl_seat_capability)) \
	Evt(O(C, Name, 2), S(Name))

typedef enum wl_seat_capability : u32 {
	WL_SEAT_CAPABILITY_POINTER	= 0x1,
	WL_SEAT_CAPABILITY_KEYBOARD = 0x2,
	WL_SEAT_CAPABILITY_TOUCH	= 0x4,
} wl_seat_capability;

typedef enum wl_seat_error : u32 {
	WL_SEAT_ERROR_MISSING_CAPABILITY = 0,
} wl_seat_error;

#define WL_POINTER(Def, Btn, Req, Evt, C)                                \
	Def(WlPointer, wl_pointer, WL_SEAT)                                  \
	Req(O(C, SetCursor),                                                 \
		U(Serial),                                                       \
		O(, WL_SURFACE, true),                                           \
		I(HotspotX),                                                     \
		I(HotspotY))                                                     \
	Req(D(C, Release, 3))                                                \
	Evt(O(C, Enter), U(Serial), O(WL_SURFACE), R(SurfaceX), R(SurfaceY)) \
	Evt(O(C, Leave), U(Serial), O(WL_SURFACE))                           \
	Evt(O(C, Motion), U(Time), R(SurfaceX), R(SurfaceY))                 \
	Evt(O(C, Button),                                                    \
		U(Serial),                                                       \
		U(Time),                                                         \
		U(Button),                                                       \
		U(State, wl_pointer_button_state))                               \
	Evt(O(C, Axis), U(Time), U(Axis, wl_pointer_axis), R(Value))         \
	Evt(O(C, Frame, 5))                                                  \
	Evt(O(C, AxisSource, 5), U(AxisSource, wl_pointer_axis_source))      \
	Evt(O(C, AxisStop, 5), U(Time), U(Axis, wl_pointer_axis))            \
	Evt(O(C, AxisDiscrete, 5, 7), U(Axis, wl_pointer_axis), I(Discrete)) \
	Evt(O(C, AxisValue120, 8), U(Axis, wl_pointer_axis), I(Value120))    \
	Evt(O(C, AxisRelativeDirection, 9),                                  \
		U(Axis, wl_pointer_axis),                                        \
		U(Direction, wl_pointer_axis_relative_direction))                \
	Evt(O(C, Warp, 11), R(SurfaceX), R(SurfaceY))

typedef enum wl_pointer_error : u32 {
	WL_POINTER_ERROR_ROLE = 0,
} wl_pointer_error;

typedef enum wl_pointer_button_state : u32 {
	WL_POINTER_BUTTON_STATE_RELEASED = 0,
	WL_POINTER_BUTTON_STATE_PRESSED	 = 1,
} wl_pointer_button_state;

typedef enum wl_pointer_axis : u32 {
	WL_POINTER_AXIS_VERTICAL_SCROLL	  = 0,
	WL_POINTER_AXIS_HORIZONTAL_SCROLL = 1,
} wl_pointer_axis;

typedef enum wl_pointer_axis_source : u32 {
	WL_POINTER_AXIS_SOURCE_WHEEL	  = 0,
	WL_POINTER_AXIS_SOURCE_FINGER	  = 1,
	WL_POINTER_AXIS_SOURCE_CONTINUOUS = 2,
	WL_POINTER_AXIS_SOURCE_WHEEL_TILT = 3,
} wl_pointer_axis_source;

typedef enum wl_pointer_axis_relative_direction : u32 {
	WL_POINTER_AXIS_RELATIVE_DIRECTION_IDENTICAL = 0,
	WL_POINTER_AXIS_RELATIVE_DIRECTION_INVERTED	 = 1,
} wl_pointer_axis_relative_direction;

#define WL_KEYBOARD(Def, Btn, Req, Evt, C)                                  \
	Def(WlKeyboard, wl_keyboard, WL_SEAT)                                   \
	Req(D(C, Release, 3))                                                   \
	Evt(O(C, Keymap), U(Format, wl_keyboard_keymap_format), F(Fd), U(Size)) \
	Evt(O(C, Enter), U(Serial), O(WL_SURFACE), A(Keys))                     \
	Evt(O(C, Leave), U(Serial), O(WL_SURFACE))                              \
	Evt(O(C, Key),                                                          \
		U(Serial),                                                          \
		U(Time),                                                            \
		U(Key),                                                             \
		U(State, wl_keyboard_key_state))                                    \
	Evt(O(C, Modifiers),                                                    \
		U(Serial),                                                          \
		U(ModsDepressed),                                                   \
		U(ModsLatched),                                                     \
		U(ModsLocked),                                                      \
		U(Group))                                                           \
	Evt(O(C, RepeatInfo, 4), I(Rate), I(Delay))

typedef enum wl_keyboard_keymap_format : u32 {
	WL_KEYBOARD_KEYMAP_FORMAT_NO_KEYMAP = 0,
	WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1	= 1,
} wl_keyboard_keymap_format;

typedef enum wl_keyboard_key_state : u32 {
	WL_KEYBOARD_KEY_STATE_RELEASED = 0,
	WL_KEYBOARD_KEY_STATE_PRESSED  = 1,
	WL_KEYBOARD_KEY_STATE_REPEATED = 2,	 // v10
} wl_keyboard_key_state;

#define WL_TOUCH(Def, Btn, Req, Evt, C)                                   \
	Def(WlTouch, wl_touch, WL_SEAT)                                       \
	Req(D(C, Release, 3))                                                 \
	Evt(O(C, Down), U(Serial), U(Time), O(WL_SURFACE), I(Id), R(X), R(Y)) \
	Evt(O(C, Up), U(Serial), U(Time), I(Id))                              \
	Evt(O(C, Motion), U(Time), I(Id), R(X), R(Y))                         \
	Evt(O(C, Frame))                                                      \
	Evt(O(C, Cancel))                                                     \
	Evt(O(C, Shape, 6), I(Id), R(Major), R(Minor))                        \
	Evt(O(C, Orientation, 6), I(Id), R(Orientation))

#define WL_OUTPUT(Def, Btn, Req, Evt, C)                                       \
	Def(WlOutput, wl_output, WL_REGISTRY, 4)                                   \
	Req(D(C, Release, 3))                                                      \
	Evt(O(C, Geometry),                                                        \
		I(X),                                                                  \
		I(Y),                                                                  \
		I(PhysicalWidth),                                                      \
		I(PhysicalHeight),                                                     \
		I(Subpixel, wl_output_subpixel),                                       \
		S(Make),                                                               \
		S(Model),                                                              \
		I(Transform, wl_output_transform))                                     \
	Evt(O(C, Mode), U(Flags, wl_output_mode), I(Width), I(Height), I(Refresh)) \
	Evt(O(C, Done, 2))                                                         \
	Evt(O(C, Scale, 2), I(Factor))                                             \
	Evt(O(C, Name, 4), S(Name))                                                \
	Evt(O(C, Description, 4), S(Description))

typedef enum wl_output_subpixel : u32 {
	WL_OUTPUT_SUBPIXEL_UNKNOWN		  = 0,
	WL_OUTPUT_SUBPIXEL_NONE			  = 1,
	WL_OUTPUT_SUBPIXEL_HORIZONTAL_RGB = 2,
	WL_OUTPUT_SUBPIXEL_HORIZONTAL_BGR = 3,
	WL_OUTPUT_SUBPIXEL_VERTICAL_RGB	  = 4,
	WL_OUTPUT_SUBPIXEL_VERTICAL_BGR	  = 5,
} wl_output_subpixel;

typedef enum wl_output_transform : u32 {
	WL_OUTPUT_TRANSFORM_NORMAL		= 0,
	WL_OUTPUT_TRANSFORM_90			= 1,
	WL_OUTPUT_TRANSFORM_180			= 2,
	WL_OUTPUT_TRANSFORM_270			= 3,
	WL_OUTPUT_TRANSFORM_FLIPPED		= 4,
	WL_OUTPUT_TRANSFORM_FLIPPED_90	= 5,
	WL_OUTPUT_TRANSFORM_FLIPPED_180 = 6,
	WL_OUTPUT_TRANSFORM_FLIPPED_270 = 7,
} wl_output_transform;

typedef enum wl_output_mode : u32 {
	WL_OUTPUT_MODE_CURRENT	 = 0x1,
	WL_OUTPUT_MODE_PREFERRED = 0x2,
} wl_output_mode;

#define WL_REGION(Def, Btn, Req, Evt, C)                 \
	Def(WlRegion, wl_region, WL_COMPOSITOR)              \
	Req(D(C, Destroy))                                   \
	Req(O(C, Add), I(X), I(Y), I(Width), I(Height))      \
	Req(O(C, Subtract), I(X), I(Y), I(Width), I(Height))

#define WL_SUBCOMPOSITOR(Def, Btn, Req, Evt, C)         \
	Def(WlSubcompositor, wl_subcompositor, WL_REGISTRY) \
	Req(D(C, Destroy))                                  \
	Req(O(C, GetSubsurface),                            \
		N(WL_SUBSURFACE),                               \
		O(WL_SURFACE),                                  \
		O(Parent, WL_SURFACE))

typedef enum wl_subcompositor_error : u32 {
	WL_SUBCOMPOSITOR_ERROR_BAD_SURFACE = 0,
	WL_SUBCOMPOSITOR_ERROR_BAD_PARENT  = 1,
} wl_subcompositor_error;

#define WL_SUBSURFACE(Def, Btn, Req, Evt, C)           \
	Def(WlSubsurface, wl_subsurface, WL_SUBCOMPOSITOR) \
	Req(D(C, Destroy))                                 \
	Req(O(C, SetPosition), I(X), I(Y))                 \
	Req(O(C, PlaceAbove), O(Sibling, WL_SURFACE))      \
	Req(O(C, PlaceBelow), O(Sibling, WL_SURFACE))      \
	Req(O(C, SetSync))                                 \
	Req(O(C, SetDesync))

typedef enum wl_subsurface_error : u32 {
	WL_SUBSURFACE_ERROR_BAD_SURFACE = 0,
} wl_subsurface_error;

#define WL_FIXES(Def, Btn, Req, Evt, C)                    \
	Def(WlFixes, wl_fixes, WL_REGISTRY, 2)                 \
	Req(D(C, Destroy))                                     \
	Req(O(C, DestroyRegistry), D(WL_REGISTRY))             \
	Req(O(C, AckGlobalRemove, 2), O(WL_REGISTRY), U(Name))

typedef enum wl_fixes_error : u32 {
	WL_FIXES_ERROR_INVALID_ACK_REMOVE = 0,	// v2
} wl_fixes_error;

WL_DECLARE_HEADER(WL_DISPLAY)
WL_DECLARE_HEADER(WL_REGISTRY)
WL_DECLARE_HEADER(WL_CALLBACK)
WL_DECLARE_HEADER(WL_COMPOSITOR)
WL_DECLARE_HEADER(WL_SHM_POOL)
WL_DECLARE_HEADER(WL_SHM)
WL_DECLARE_HEADER(WL_BUFFER)
WL_DECLARE_HEADER(WL_DATA_OFFER)
WL_DECLARE_HEADER(WL_DATA_SOURCE)
WL_DECLARE_HEADER(WL_DATA_DEVICE)
WL_DECLARE_HEADER(WL_DATA_DEVICE_MANAGER)
WL_DECLARE_HEADER(WL_SHELL)
WL_DECLARE_HEADER(WL_SHELL_SURFACE)
WL_DECLARE_HEADER(WL_SURFACE)
WL_DECLARE_HEADER(WL_SEAT)
WL_DECLARE_HEADER(WL_POINTER)
WL_DECLARE_HEADER(WL_KEYBOARD)
WL_DECLARE_HEADER(WL_TOUCH)
WL_DECLARE_HEADER(WL_OUTPUT)
WL_DECLARE_HEADER(WL_REGION)
WL_DECLARE_HEADER(WL_SUBCOMPOSITOR)
WL_DECLARE_HEADER(WL_SUBSURFACE)
WL_DECLARE_HEADER(WL_FIXES)

typedef enum wl_client_error {
	WL_CLIENT_ERROR_NONE,

	WL_CLIENT_ERROR_DISCONNECTED,
	WL_CLIENT_ERROR_CLEANUP,
	WL_CLIENT_ERROR_NO_MEMORY,
	WL_CLIENT_ERROR_BUFFER_OVERFLOW,
	WL_CLIENT_ERROR_TOO_MANY_INTERFACES,
	WL_CLIENT_ERROR_TOO_MANY_OBJECTS,
	WL_CLIENT_ERROR_TOO_MANY_REFS,
	WL_CLIENT_ERROR_BAD_EVENT,
	WL_CLIENT_ERROR_CROSSED_DISPLAYS,
	WL_CLIENT_ERROR_UNKNOWN_INTERFACE,
	WL_CLIENT_ERROR_VERSION_NOT_SUPPORTED,
	WL_CLIENT_ERROR_REQUEST_TOO_LARGE,
	WL_CLIENT_ERROR_INVALID_ARGUMENT,
} wl_client_error;

typedef enum wl_debug_kind {
	WL_DEBUG_REQUEST_QUEUED			 = 0x01,
	WL_DEBUG_EVENT_RECEIVED			 = 0x02,
	WL_DEBUG_EVENT_HANDLED			 = 0x04,
	WL_DEBUG_EVENT_UNHANDLED		 = 0x08,
	WL_DEBUG_EVENT_DROPPED_BY_OBJECT = 0x10,
	WL_DEBUG_EVENT_DROPPED_BY_QUEUE	 = 0x20,

	WL_DEBUG_REQUEST		  = WL_DEBUG_REQUEST_QUEUED,
	WL_DEBUG_EVENT_DISPATCHED = WL_DEBUG_EVENT_HANDLED
		| WL_DEBUG_EVENT_UNHANDLED,
	WL_DEBUG_EVENT_DROPPED = WL_DEBUG_EVENT_DROPPED_BY_OBJECT
		| WL_DEBUG_EVENT_DROPPED_BY_QUEUE,
	WL_DEBUG_EVENT_DISCARDED = WL_DEBUG_EVENT_UNHANDLED
		| WL_DEBUG_EVENT_DROPPED,
	WL_DEBUG_EVENT = WL_DEBUG_EVENT_RECEIVED
		| WL_DEBUG_EVENT_DISPATCHED
		| WL_DEBUG_EVENT_DROPPED,
	WL_DEBUG_METHOD = WL_DEBUG_REQUEST_QUEUED | WL_DEBUG_EVENT_RECEIVED,
	WL_DEBUG_ALL	= WL_DEBUG_REQUEST | WL_DEBUG_EVENT
} wl_debug_kind;

typedef void (*wl_client_error_callback)(
	const wl_display *Display,
	const wl_object	 *Object,
	wl_client_error	  Code,
	wl_string		  Message
);

typedef void (*wl_debug_callback)(
	const wl_display		  *Display,
	wl_debug_kind			   Kind,
	const wl_interface		  *Interface,
	wl_uint					   ObjectId,
	wl_uint					   Version,
	const wl_interface_method *Method,
	wl_string				   Args
);

WL_DEFINE_HEADER(WL_OBJECT)
WL_DEFINE_HEADER(WL_DISPLAY)
WL_DEFINE_HEADER(WL_REGISTRY)
WL_DEFINE_HEADER(WL_CALLBACK)
WL_DEFINE_HEADER(WL_COMPOSITOR)
WL_DEFINE_HEADER(WL_SHM_POOL)
WL_DEFINE_HEADER(WL_SHM)
WL_DEFINE_HEADER(WL_BUFFER)
WL_DEFINE_HEADER(WL_DATA_OFFER)
WL_DEFINE_HEADER(WL_DATA_SOURCE)
WL_DEFINE_HEADER(WL_DATA_DEVICE)
WL_DEFINE_HEADER(WL_DATA_DEVICE_MANAGER)
WL_DEFINE_HEADER(WL_SHELL)
WL_DEFINE_HEADER(WL_SHELL_SURFACE)
WL_DEFINE_HEADER(WL_SURFACE)
WL_DEFINE_HEADER(WL_SEAT)
WL_DEFINE_HEADER(WL_POINTER)
WL_DEFINE_HEADER(WL_KEYBOARD)
WL_DEFINE_HEADER(WL_TOUCH)
WL_DEFINE_HEADER(WL_OUTPUT)
WL_DEFINE_HEADER(WL_REGION)
WL_DEFINE_HEADER(WL_SUBCOMPOSITOR)
WL_DEFINE_HEADER(WL_SUBSURFACE)
WL_DEFINE_HEADER(WL_FIXES)

exported wl_display *WlDisplay(heap *Heap);
exported wl_display *WlDisplayFromFd(heap *Heap, sys_fd SocketFd);
exported wl_display *WlDisplayFromName(heap *Heap, string SocketName);
exported string		 WlClientErrorName(wl_client_error Code);
exported string		 WlDebugKindName(wl_debug_kind Kind);
