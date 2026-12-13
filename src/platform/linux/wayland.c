/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "wayland.h"

#include "../module.h"

#include <platform/linux.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <util/string.h>
#include <util/vector.h>
#include <wayland.h>
#include <wayland/core.h>
#include <wayland/stable-linux-dmabuf-v1.h>
#include <wayland/stable-xdg-shell.h>

// void
// Wayland_Buffer_Release(wayland_buffer *This)
// {
// 	Wayland_DebugLog(This, "Released by compositor\n");

// 	wayland_window_state *Window = &_G.Wayland.Window;

// 	if (Window->Buffers[1] == This) {
// 		Window->Buffers[1] = Window->Buffers[0];
// 		Window->Buffers[0] = This;
// 	}
// }

// void
// Wayland_XdgSurface_Configure(wayland_xdg_surface *This, u32 Serial)
// {
// 	Wayland_DebugLog(
// 		This,
// 		"Requested configure. Acknowledging with serial "
// 		"%u\n",
// 		Serial
// 	);

// 	Wayland_XdgSurface_AckConfigure(This, Serial);
// }

// void
// Wayland_XdgToplevel_Configure(
// 	wayland_xdg_toplevel *This,
// 	s32					  Width,
// 	s32					  Height,
// 	wayland_array		  States
// )
// {
// 	Wayland_DebugLog(
// 		This,
// 		"Requested configure with dimensions %dx%d and "
// 		"states:",
// 		Width,
// 		Height
// 	);

// 	for (usize I = 0; I < States.Size / 4; I++)
// 		FPrintL("%s %d", CString(I ? "," : ""), States.Data[I]);
// 	FPrintL("\n");
// }

// void
// Wayland_XdgToplevel_Close(wayland_xdg_toplevel *This)
// {
// 	Wayland_DebugLog(This, "Requested to close\n");

// 	_G.ExecutionState		 = EXECUTION_ENDED;
// 	_G.Wayland.ThreadRunning = FALSE;
// }

// void
// Wayland_XdgToplevel_ConfigureBounds(
// 	wayland_xdg_toplevel *This,
// 	s32					  Width,
// 	s32					  Height
// )
// {
// 	Wayland_DebugLog(
// 		This,
// 		"Requested to constrain bounds to %dx%d\n",
// 		Width,
// 		Height
// 	);

// 	if (Width || Height) {
// 		_G.Wayland.MaxWindowSize.X = Width;
// 		_G.Wayland.MaxWindowSize.Y = Height;
// 	}
// }

// void
// Wayland_XdgToplevel_WmCapabilities(
// 	wayland_xdg_toplevel *This,
// 	wayland_array		  Capabilities
// )
// {
// 	Wayland_DebugLog(This, "Advertized window manager capabilities:");

// 	for (usize I = 0; I < Capabilities.Size / 4; I++)
// 		FPrintL("%s %d", CString(I ? "," : ""), Capabilities.Data[I]);
// 	FPrintL("\n");
// }

// void
// Wayland_ZwpLinuxBufferParamsV1_Created(
// 	wayland_zwp_linux_buffer_params_v1 *This,
// 	wayland_buffer					   *Buffer
// )
// {
// 	Wayland_DebugLog(
// 		This,
// 		"Created dmabuf buffer %s\n",
// 		Wayland_GetDisplayName(Buffer)
// 	);

// 	usize I = _G.Wayland.Window.Buffers[0] != NULL;

// 	Buffer->Release = Wayland_Buffer_Release;
// 	Wayland_LinkEventQueue((vptr) Buffer, &_G.Wayland.EventQueue);

// 	_G.Wayland.Window.Buffers[I] = Buffer;
// }

// void
// Wayland_ZwpLinuxBufferParamsV1_Failed(wayland_zwp_linux_buffer_params_v1
// *This) { Wayland_DebugLog(This, "Failed to create dmabuf buffer\n"); }

// void
// Wayland_ZwpLinuxDmabufFeedbackV1_Done(
// 	wayland_zwp_linux_dmabuf_feedback_v1 *This
// )
// {
// 	Wayland_DebugLog(This, "Feedback is complete\n");

// 	if (_G.Wayland.DrmFormat) {
// 		c08 *C = (c08 *) &_G.Wayland.DrmFormat;
// 		Wayland_DebugLog(
// 			This,
// 			"- Selected Format: %#x ('%c%c%c%c')\n",
// 			_G.Wayland.DrmFormat,
// 			C[0],
// 			C[1],
// 			C[2],
// 			C[3]
// 		);
// 		Wayland_DebugLog(
// 			This,
// 			"- Selected Modifier: %0#18llx\n",
// 			_G.Wayland.DrmFormatModifier
// 		);
// 	}

// 	Sys_MUnmap(_G.Wayland.DrmFormats, _G.Wayland.DrmFormatsSize);
// 	_G.Wayland.DrmFormats	  = NULL;
// 	_G.Wayland.DrmFormatsSize = 0;
// }

// void
// Wayland_ZwpLinuxDmabufFeedbackV1_FormatTable(
// 	wayland_zwp_linux_dmabuf_feedback_v1 *This,
// 	s32									  Fd,
// 	u32									  Size
// )
// {
// 	Wayland_DebugLog(This, "Sent format table (fd %d, %d bytes)\n", Fd, Size);

// 	vptr FormatData =
// 		Sys_MMap(NULL, Size, SYS_PROT_READ, SYS_MAP_PRIVATE, Fd, 0);
// 	Assert(FormatData && (usize) FormatData <= (usize) -4096);
// 	Sys_Close(Fd);

// 	_G.Wayland.DrmFormatsSize = Size;
// 	_G.Wayland.DrmFormats	  = FormatData;
// }

// void
// Wayland_ZwpLinuxDmabufFeedbackV1_MainDevice(
// 	wayland_zwp_linux_dmabuf_feedback_v1 *This,
// 	wayland_array						  Device
// )
// {
// 	Wayland_DebugLog(
// 		This,
// 		"Sent main device (%d bytes, %#llx)\n",
// 		Device.Size,
// 		*(u64 *) Device.Data
// 	);
// }

// void
// Wayland_ZwpLinuxDmabufFeedbackV1_TrancheDone(
// 	wayland_zwp_linux_dmabuf_feedback_v1 *This
// )
// { Wayland_DebugLog(This, "Tranche feedback is complete\n"); }

// void
// Wayland_ZwpLinuxDmabufFeedbackV1_TrancheTargetDevice(
// 	wayland_zwp_linux_dmabuf_feedback_v1 *This,
// 	wayland_array						  Device
// )
// {
// 	Wayland_DebugLog(
// 		This,
// 		"Sent tranche target device (%d bytes, %#llx)\n",
// 		Device.Size,
// 		*(u64 *) Device.Data
// 	);

// 	Assert(Device.Size == sizeof(sys_dev));
// 	sys_dev DeviceId = Device.Data[0];
// 	if (Device.Size == 8) DeviceId |= (sys_dev) Device.Data[1] << 32;

// 	s32 Fd = Drm_OpenRenderNodeFromDevice(DeviceId);
// 	if (Fd < 0) {
// 		Wayland_DebugLog(This, "Failed to open device node! code %d\n", -Fd);
// 		goto error;
// 	}

// 	s32 NodeType = Drm_GetNodeType(Fd);
// 	if (NodeType < 0) goto error;

// 	_G.Wayland.DrmFd = Fd;
// 	return;

// error:
// 	if (Fd >= 0) Drm_CloseDriver(Fd);
// }

// void
// Wayland_ZwpLinuxDmabufFeedbackV1_TrancheFormats(
// 	wayland_zwp_linux_dmabuf_feedback_v1 *This,
// 	wayland_array						  Indices
// )
// {
// 	Wayland_DebugLog(This, "Sent supported format indices for this tranche\n");

// 	if (_G.Wayland.DrmFormat) return;

// 	u16	 *IndicesData = (u16 *) Indices.Data;
// 	usize IndexCount  = Indices.Size / sizeof(u16);
// 	for (usize I = 0; I < IndexCount; I++) {
// 		u16 Index = IndicesData[I];

// 		wayland_dmabuf_format_entry Format = _G.Wayland.DrmFormats[Index];

// 		b08 FormatMatches	= Format.Format == DRM_FORMAT_XRGB8888
// 						   || Format.Format == DRM_FORMAT_XBGR8888
// 						   || Format.Format == DRM_FORMAT_ARGB8888;
// 		b08 ModifierMatches = Format.Modifier == DRM_FORMAT_MOD_INVALID;
// 		if (FormatMatches && ModifierMatches) {
// 			_G.Wayland.DrmFormat		 = Format.Format;
// 			_G.Wayland.DrmFormatModifier = Format.Modifier;
// 		}
// 		c08 *C = (c08 *) &Format.Format;
// 		Wayland_DebugLog(
// 			This,
// 			"- Format %#x ('%c%c%c%c'), Modifier %0#18llx\n",
// 			Format.Format,
// 			C[0],
// 			C[1],
// 			C[2],
// 			C[3],
// 			Format.Modifier
// 		);
// 	}
// }

// void
// Wayland_ZwpLinuxDmabufFeedbackV1_TrancheFlags(
// 	wayland_zwp_linux_dmabuf_feedback_v1			  *This,
// 	wayland_zwp_linux_dmabuf_feedback_v1_tranche_flags Flags
// )
// { Wayland_DebugLog(This, "Sent flags for this tranche: %#x\n", Flags); }

// void
// Wayland_Callback_Done_Frame(wayland_callback *This, u32 CallbackData)
// {
// 	Wayland_DebugLog(This, "Notified of frame at time %d\n", CallbackData);

// 	wayland_window_state *Window = &_G.Wayland.Window;

// 	wayland_callback *FrameCallback = Wayland_Surface_Frame(Window->Surface);
// 	FrameCallback->Done				= Wayland_Callback_Done_Frame;
// 	Wayland_LinkEventQueue((vptr) FrameCallback, &_G.Wayland.EventQueue);

// 	Window->FrameCallback = FrameCallback;
// 	Wayland_SwapBuffers();
// }

static void
HandleWmBasePing(xdg_wm_base * nonnull This, u32 Serial)
{ This->Do->Pong(This, Serial); }

static void
HandleRelPtrRelativeMotion(
	zwp_relative_pointer_v1 * nonnull This,
	wl_uint							  MicroTimeHigh,
	wl_uint							  MicroTimeLow,
	wl_fixed						  DeltaX,
	wl_fixed						  DeltaY,
	wl_fixed						  DeltaXUnaccel,
	wl_fixed						  DeltaYUnaccel
)
{
	(void) This;
	(void) MicroTimeHigh, (void) MicroTimeLow;
	(void) DeltaXUnaccel, (void) DeltaYUnaccel;
	_G.CursorPos = V2s32_Add(_G.CursorPos, V2s32(DeltaX.Whole, DeltaY.Whole));
}

static void
HandleKeyboardKeymap(
	wl_keyboard * nonnull	  This,
	wl_keyboard_keymap_format Format,
	wl_file					  Fd,
	wl_uint					  Size
)
{
	seat_state *SeatState	= This->UserData;
	SeatState->KeymapFormat = Format;
	SeatState->KeymapSize	= Size;
	SeatState->KeymapData =
		Sys_MMap(nullptr, Size, SYS_PROT_READ, SYS_MAP_PRIVATE, Fd, 0);
	Sys_Close(Fd);

	if ((usize) SeatState->KeymapData >= (usize) -SYS_MAX_ERRNO) {
		SeatState->KeymapData = nullptr;
		SeatState->KeymapSize = 0;
		return;
	}

	// TODO Handle key events
}

static void
HandleKeyboardEnter(
	wl_keyboard * nonnull This,
	wl_uint				  Serial,
	wl_surface * nullable Surface,
	wl_array			  Keys
)
{
	(void) Serial, (void) Keys;
	display_state *State = This->Display->UserData;
	if (State->Surface == Surface) {
		_G.FocusState		= FOCUS_CLIENT;
		_G.CursorIsDisabled = true;	 // TODO: Properly capture cursor
	}
}

static void
HandleKeyboardLeave(
	wl_keyboard * nonnull This,
	wl_uint				  Serial,
	wl_surface * nullable Surface
)
{
	(void) Serial;
	display_state *State = This->Display->UserData;
	if (State->Surface == Surface) {
		_G.FocusState = FOCUS_NONE;
		Mem_Set(_G.Keys, 0, sizeof(_G.Keys));
		Mem_Set(_G.Buttons, 0, sizeof(_G.Buttons));
	}
}

static void
HandleSeatCapabilities(wl_seat * nonnull This, wl_seat_capability Capabilities)
{
	display_state *State	 = This->Display->UserData;
	seat_state	  *SeatState = This->UserData;

	b08 HasPointer = Capabilities & WL_SEAT_CAPABILITY_POINTER;
	if (HasPointer && !SeatState->Pointer) {
		SeatState->Pointer = This->Do->GetPointer(This);
		SeatState->RelPtr  = State->RelPtrMgr->Do->GetRelativePointer(
			State->RelPtrMgr,
			SeatState->Pointer
		);
		SeatState->RelPtr->On->RelativeMotion = HandleRelPtrRelativeMotion;
	} else if (!HasPointer && SeatState->Pointer) {
		SeatState->RelPtr->Do->Destroy(SeatState->RelPtr);
		SeatState->RelPtr = nullptr;
		if (SeatState->Pointer->Version >= 3)
			SeatState->Pointer->Do->Release(SeatState->Pointer);
		else SeatState->Pointer->Free(SeatState->Pointer);
		SeatState->Pointer = nullptr;
	}

	b08 HasKeyboard = Capabilities & WL_SEAT_CAPABILITY_KEYBOARD;
	if (HasKeyboard && !SeatState->Keyboard) {
		SeatState->Keyboard				= This->Do->GetKeyboard(This);
		SeatState->Keyboard->On->Keymap = HandleKeyboardKeymap;
		SeatState->Keyboard->On->Enter	= HandleKeyboardEnter;
		SeatState->Keyboard->On->Leave	= HandleKeyboardLeave;
		SeatState->Keyboard->UserData	= SeatState;
	} else if (!HasKeyboard && SeatState->Keyboard) {
		if (SeatState->KeymapData) {
			Sys_MUnmap(SeatState->KeymapData, SeatState->KeymapSize);
			SeatState->KeymapFormat = 0;
			SeatState->KeymapSize	= 0;
			SeatState->KeymapData	= nullptr;
		}
		if (SeatState->Keyboard->Version >= 3)
			SeatState->Keyboard->Do->Release(SeatState->Keyboard);
		else SeatState->Keyboard->Free(SeatState->Keyboard);
		SeatState->Keyboard = nullptr;
	}

	SeatState->Capabilities = Capabilities;
}

static void
HandleSeatName(wl_seat * nonnull This, wl_string Name)
{
	display_state *State	 = This->Display->UserData;
	seat_state	  *SeatState = This->UserData;
	SeatState->Name			 = HString(State->Heap, Name);
}

static void
HandleRegistryGlobal(
	wl_registry * nonnull This,
	wl_uint				  Name,
	wl_string			  InterfaceName,
	wl_uint				  Version
)
{
	display_state * nonnull State = This->Display->UserData;

	const wl_interface *Interface = This->FindInterface(This, InterfaceName);
	if (!Interface) return;

	if (Interface == WlCompositorInterface) {
		State->Compositor =
			(wl_compositor *)
				This->Do->Bind(This, Name, Interface, MAX(Version, 7));
		HashMap_Add(&State->Globals, &Name, &State->Compositor);
	} else if (Interface == WlFixesInterface) {
		State->Fixes =
			(wl_fixes *) This->Do->Bind(This, Name, Interface, MAX(Version, 2));
		HashMap_Add(&State->Globals, &Name, &State->Fixes);
	} else if (Interface == WlSeatInterface) {
		State->Seat =
			(wl_seat *) This->Do->Bind(This, Name, Interface, MAX(Version, 11));
		State->Seat->On->Capabilities = HandleSeatCapabilities;
		State->Seat->On->Name		  = HandleSeatName;
		State->Seat->UserData		  = &State->SeatState;
		HashMap_Add(&State->Globals, &Name, &State->Seat);
	} else if (Interface == XdgWmBaseInterface) {
		State->WmBase =
			(xdg_wm_base *)
				This->Do->Bind(This, Name, Interface, MAX(Version, 1));
		State->WmBase->On->Ping = HandleWmBasePing;
		HashMap_Add(&State->Globals, &Name, &State->WmBase);
	} else if (Interface == ZwpLinuxDmabufV1Interface) {
		State->Dmabuf =
			(zwp_linux_dmabuf_v1 *)
				This->Do->Bind(This, Name, Interface, MAX(Version, 6));
		HashMap_Add(&State->Globals, &Name, &State->Dmabuf);
	} else if (Interface == ZwpRelativePointerManagerV1Interface) {
		State->RelPtrMgr =
			(zwp_relative_pointer_manager_v1 *)
				This->Do->Bind(This, Name, Interface, MAX(Version, 1));
		HashMap_Add(&State->Globals, &Name, &State->RelPtrMgr);
	}
}

static void
DestroyGlobal(display_state * nonnull State, wl_object * nonnull Global)
{
	void *Object = Global;

	if (Object == State->Compositor) {
		if (State->Compositor->Version >= 7)
			State->Compositor->Do->Release(State->Compositor);
		else State->Compositor->Free(State->Compositor);
		State->Compositor = nullptr;
	} else if (Object == State->Fixes) {
		State->Fixes->Do->Destroy(State->Fixes);
		State->Fixes = nullptr;
	} else if (Object == State->Seat) {
		HandleSeatCapabilities(State->Seat, 0);
		seat_state *SeatState = State->Seat->UserData;
		Heap_FreeA(SeatState->Name.Text);
		SeatState->Name = NString();
		if (State->Seat->Version >= 5) State->Seat->Do->Release(State->Seat);
		else State->Seat->Free(State->Seat);
		State->Seat = nullptr;
	} else if (Object == State->WmBase) {
		State->WmBase->Do->Destroy(State->WmBase);
		State->WmBase = nullptr;
	} else if (Object == State->Dmabuf) {
		State->Dmabuf->Do->Destroy(State->Dmabuf);
		State->Dmabuf = nullptr;
	} else if (Object == State->RelPtrMgr) {
		State->RelPtrMgr->Do->Destroy(State->RelPtrMgr);
		State->RelPtrMgr = nullptr;
	}
}

static void
HandleRegistryGlobalRemove(wl_registry * nonnull This, wl_uint Name)
{
	display_state *State = This->Display->UserData;

	if (State->Fixes && State->Fixes->Version >= 2)
		State->Fixes->Do->AckGlobalRemove(State->Fixes, This, Name);

	void *Global;
	if (HashMap_Remove(&State->Globals, &Name, nullptr, &Global))
		DestroyGlobal(State, Global);
}

static void
HandleDisplayError(
	wl_display * nonnull	   This,
	const wl_object * nullable Object,
	wl_uint					   Code,
	wl_string				   Message
)
{
	(void) This;
	if (Object)
		FPrintL(
			"[ERROR] [%d] [Wayland] object error in %sv%u@%u: code %d: %s\n",
			Sys_GetTid(),
			Object->Interface->Name,
			Object->Version,
			Object->Id,
			Code,
			Message
		);
	else
		FPrintL(
			"[ERROR] [%d] [Wayland] error in destroyed object: code %d: %s\n",
			Sys_GetTid(),
			Code,
			Message
		);
	STOP;
}

static void
HandleClientError(
	const wl_display * nonnull This,
	const wl_object * nullable Object,
	wl_client_error			   Code,
	wl_string				   Message
)
{
	(void) This;
	if (Object)
		FPrintL(
			"[ERROR] [%d] [Wayland] client error in %sv%u@%u: %s: %s\n",
			Sys_GetTid(),
			Object->Interface->Name,
			Object->Version,
			Object->Id,
			WlClientErrorName(Code),
			Message
		);
	else
		FPrintL(
			"[ERROR] [%d] [Wayland] client error: %s: %s\n",
			Sys_GetTid(),
			WlClientErrorName(Code),
			Message
		);
	STOP;
}

static void
HandleClientDebug(
	const wl_display * nonnull			Display,
	wl_debug_kind						Kind,
	const wl_interface * nonnull		Interface,
	wl_uint								ObjectId,
	wl_uint								Version,
	const wl_interface_method * nonnull Method,
	wl_string							Args
)
{
	// FUTURE: Thread names
	(void) Display;
	FPrintL(
		"[DEBUG] [%d] [Wayland] %s: %sv%u@%u.%s(%s)\n",
		Sys_GetTid(),
		WlDebugKindName(Kind),
		Interface->Name,
		Version,
		ObjectId,
		Method->Name,
		Args
	);
}

static s32
HandleEvents(void * nonnull Data)
{
	wl_display *Display = Data;
	while (Display->Queue->Next(Display->Queue, -1));
	return 0;
}

static void
DestroyDisplay(wl_display * nonnull Display)
{
	display_state *State = Display->UserData;

	if (State->Fixes)
		State->Fixes->Do->DestroyRegistry(State->Fixes, State->Registry);
	else State->Registry->Free(State->Registry);

	HASHMAP_FOREACH_VALUE (&State->Globals, wl_object *)
		DestroyGlobal(State, It);

	HashMap_Free(&State->Globals);
	Heap_FreeA(State);
	Display->Free(Display);
}

wl_display * nullable
CreateWaylandDisplay(heap * nonnull Heap)
{
	wl_display *Display = WlDisplay(nullptr);
	if (!Display) return nullptr;

	Display->OnClientError(Display, HandleClientError);
#ifdef _DEBUG
	Display->MaskDebug(Display, WL_DEBUG_ALL);
	Display->OnDebug(Display, HandleClientDebug);
#endif
	Display->On->Error = HandleDisplayError;

	display_state *State = Display->UserData =
		Heap_AllocateA(Heap, sizeof(display_state));
	*State = (display_state){.Heap = Heap};

	State->Registry					  = Display->Do->GetRegistry(Display);
	State->Registry->On->Global		  = HandleRegistryGlobal;
	State->Registry->On->GlobalRemove = HandleRegistryGlobalRemove;
	State->Globals =
		HashMap_Init(Heap, sizeof(wl_uint), sizeof(wl_object * nonnull));

	Display->Sync(Display, -1);

	if (!State->WmBase
		|| !State->Dmabuf
		|| !State->RelPtrMgr
		|| !Display->IsConnected(Display))
	{
		DestroyDisplay(Display);
		return nullptr;
	}

	b08 Success =
		Platform_CreateThread(&State->EventThread, HandleEvents, Display);
	if (!Success) {
		DestroyDisplay(Display);
		return nullptr;
	}

	return Display;
}

// void
// Wayland_SwapBuffers(void)
// {
// 	wayland_window_state *Window = &_G.Wayland.Window;

// 	u32 Index				= Window->BackBufferIndex;
// 	u32 NextIndex			= (Index + 1) % 2;
// 	Window->BackBufferIndex = NextIndex;

// 	OpenGL_Finish();

// 	Wayland_Surface_Attach(Window->Surface, Window->Buffers[Index], 0, 0);
// 	Wayland_Surface_DamageBuffer(
// 		Window->Surface,
// 		0,
// 		0,
// 		Window->Width,
// 		Window->Height
// 	);
// 	Wayland_Surface_SetBufferTransform(
// 		Window->Surface,
// 		WAYLAND_OUTPUT_TRANSFORM_FLIPPED_180
// 	);
// 	Wayland_Surface_Commit(Window->Surface);

// 	OpenGL_BindFramebuffer(
// 		GL_FRAMEBUFFER,
// 		_G.Wayland.Egl.FramebufferIds[NextIndex]
// 	);
// }

// wayland_surface *
// Wayland_CreateGLWindow(c08 *Title, usize Width, usize Height)
// {
// 	if (!Wayland_IsConnected()) return NULL;
// 	if (_G.Wayland.Window.Surface) return _G.Wayland.Window.Surface;
// 	if (!Width || !Height) return NULL;

// 	wayland_zwp_linux_dmabuf_feedback_v1 *Feedback = NULL;
// 	wayland_buffer						 *Buffer1 = NULL, *Buffer2 = NULL;
// 	wayland_surface						 *Surface	  = NULL;
// 	wayland_xdg_surface					 *XdgSurface  = NULL;
// 	wayland_xdg_toplevel				 *XdgToplevel = NULL;

// 	Wayland_DebugLog(
// 		NULL,
// 		"Creating %dx%d window titled %s...\n",
// 		Width,
// 		Height,
// 		CString(Title)
// 	);
// 	_G.Wayland.Window.Width	 = Width;
// 	_G.Wayland.Window.Height = Height;

// 	if (!_G.Wayland.ZwpLinuxDmabufV1) goto error;

// 	Surface = Wayland_Compositor_CreateSurface(_G.Wayland.Compositor);
// 	if (!Surface) goto error;
// 	Wayland_LinkEventQueue((vptr) Surface, &_G.Wayland.EventQueue);

// 	Feedback = Wayland_ZwpLinuxDmabufV1_GetSurfaceFeedback(
// 		_G.Wayland.ZwpLinuxDmabufV1,
// 		Surface
// 	);
// 	Feedback->Done		  = Wayland_ZwpLinuxDmabufFeedbackV1_Done;
// 	Feedback->FormatTable = Wayland_ZwpLinuxDmabufFeedbackV1_FormatTable;
// 	Feedback->MainDevice  = Wayland_ZwpLinuxDmabufFeedbackV1_MainDevice;
// 	Feedback->TrancheDone = Wayland_ZwpLinuxDmabufFeedbackV1_TrancheDone;
// 	Feedback->TrancheTargetDevice =
// 		Wayland_ZwpLinuxDmabufFeedbackV1_TrancheTargetDevice;
// 	Feedback->TrancheFormats = Wayland_ZwpLinuxDmabufFeedbackV1_TrancheFormats;
// 	Feedback->TrancheFlags	 = Wayland_ZwpLinuxDmabufFeedbackV1_TrancheFlags;
// 	Wayland_LinkEventQueue((vptr) Feedback, &_G.Wayland.EventQueue);

// 	XdgSurface = Wayland_XdgWmBase_GetXdgSurface(_G.Wayland.XdgWmBase, Surface);
// 	if (!XdgSurface) goto error;
// 	XdgSurface->Configure = Wayland_XdgSurface_Configure;
// 	Wayland_LinkEventQueue((vptr) XdgSurface, &_G.Wayland.EventQueue);

// 	XdgToplevel = Wayland_XdgSurface_GetToplevel(XdgSurface);
// 	if (!XdgToplevel) goto error;
// 	XdgToplevel->Configure		 = Wayland_XdgToplevel_Configure;
// 	XdgToplevel->Close			 = Wayland_XdgToplevel_Close;
// 	XdgToplevel->ConfigureBounds = Wayland_XdgToplevel_ConfigureBounds;
// 	XdgToplevel->WmCapabilities	 = Wayland_XdgToplevel_WmCapabilities;
// 	Wayland_LinkEventQueue((vptr) XdgToplevel, &_G.Wayland.EventQueue);
// 	Wayland_XdgToplevel_SetTitle(XdgToplevel, "Voxarc");
// 	Wayland_XdgToplevel_SetAppId(XdgToplevel, "voxarc");

// 	Wayland_DebugLog(NULL, "Syncing for dmabuf feedback...\n");
// 	Wayland_SyncAndHandleEvents();
// 	if (!_G.Wayland.DrmFormat) goto error;

// 	Wayland_ZwpLinuxDmabufFeedbackV1_Destroy(Feedback);
// 	Feedback = NULL;

// 	b08 GbmStatus = Gbm_Init(
// 		_G.Wayland.DrmFd,
// 		Width,
// 		Height,
// 		_G.Wayland.DrmFormat,
// 		_G.Wayland.DrmFormatModifier,
// 		&_G.Wayland.Gbm
// 	);
// 	if (!GbmStatus) goto error;

// 	if (!Egl_Init(&_G.Wayland.Gbm, _G.Heap, &_G.Wayland.Egl)) goto error;

// 	usize BufferSize = 4 * Width * Height;

// 	wayland_zwp_linux_buffer_params_v1 *BufferParams[2];
// 	for (usize I = 0; I < 2; I++) {
// 		BufferParams[I] =
// 			Wayland_ZwpLinuxDmabufV1_CreateParams(_G.Wayland.ZwpLinuxDmabufV1);
// 		BufferParams[I]->Created = Wayland_ZwpLinuxBufferParamsV1_Created;
// 		BufferParams[I]->Failed	 = Wayland_ZwpLinuxBufferParamsV1_Failed;
// 		Wayland_LinkEventQueue((vptr) BufferParams[I], &_G.Wayland.EventQueue);

// 		gbm_bo *Bo = _G.Wayland.Gbm.BufferObjects[I];
// 		Wayland_ZwpLinuxBufferParamsV1_Add(
// 			BufferParams[I],
// 			Gbm_BoGetFd(Bo),
// 			0,
// 			0,
// 			Gbm_BoGetStride(Bo),
// 			Gbm_BoGetModifier(Bo) >> 32,
// 			Gbm_BoGetModifier(Bo) & 0xFFFFFFFF
// 		);
// 		Wayland_ZwpLinuxBufferParamsV1_Create(
// 			BufferParams[I],
// 			Gbm_BoGetWidth(Bo),
// 			Gbm_BoGetHeight(Bo),
// 			Gbm_BoGetFormat(Bo),
// 			0
// 		);
// 	}

// 	Wayland_DebugLog(NULL, "Syncing for buffer creation...\n");
// 	Wayland_SyncAndHandleEvents();

// 	for (usize I = 0; I < 2; I++)
// 		Wayland_ZwpLinuxBufferParamsV1_Destroy(BufferParams[I]);

// 	Buffer1 = _G.Wayland.Window.Buffers[0];
// 	Buffer2 = _G.Wayland.Window.Buffers[1];
// 	if (!Buffer1 || !Buffer2) goto error;

// 	Wayland_Surface_Commit(Surface);

// 	wayland_window_state *Window = &_G.Wayland.Window;

// 	Window->Initialized = TRUE;
// 	Window->Surface		= Surface;
// 	Window->XdgSurface	= XdgSurface;
// 	Window->XdgToplevel = XdgToplevel;
// 	Window->Width		= Width;
// 	Window->Height		= Height;

// 	// Wait for the configure events to pass
// 	Wayland_SyncAndHandleEvents();

// 	Window->BackBufferIndex = 0;
// 	Wayland_SwapBuffers();

// 	_G.Updates |= WINDOW_RESIZED;

// 	return Surface;

// error:
// 	if (Buffer1) Wayland_Buffer_Destroy(Buffer1);
// 	if (Buffer2) Wayland_Buffer_Destroy(Buffer2);
// 	if (XdgToplevel) Wayland_XdgToplevel_Destroy(XdgToplevel);
// 	if (XdgSurface) Wayland_XdgSurface_Destroy(XdgSurface);
// 	if (Surface) Wayland_Surface_Destroy(Surface);
// 	if (Feedback) Wayland_ZwpLinuxDmabufFeedbackV1_Destroy(Feedback);
// 	Wayland_Disconnect();
// 	return NULL;
// }

// void
// Wayland_Deinit(void)
// {
// 	if (_G.Wayland.EventThread.ThreadId) {
// 		_G.Wayland.ThreadRunning = FALSE;
// 		Platform_JoinThread(_G.Wayland.EventThread);
// 	}

// 	ARRAY_LIST_FOREACH (&_G.Wayland.DrmTranches, wayland_dmabuf_tranche_entry) {
// 		Wayland_FreeArray(It.Device);
// 		Wayland_FreeArray(It.FormatIndices);
// 	}
// 	ArrayList_Free(&_G.Wayland.DrmTranches);

// 	Egl_Deinit(&_G.Wayland.Egl);
// 	Gbm_Deinit(&_G.Wayland.Gbm);
// 	if (_G.Wayland.DrmFd >= 0) Drm_CloseDriver(_G.Wayland.DrmFd);

// 	if (Wayland_IsConnected()) {
// 		if (_G.Wayland.Registry) {
// 			if (Wayland_GetVersion(_G.Wayland.Fixes) >= 2)
// 				Wayland_Fixes_DestroyRegistry(
// 					_G.Wayland.Fixes,
// 					_G.Wayland.Registry
// 				);
// 			else Wayland_DestroyClientObject((vptr) _G.Wayland.Registry);
// 		}

// 		if (_G.Wayland.Compositor) {
// 			if (Wayland_GetVersion(_G.Wayland.Compositor) >= 7)
// 				Wayland_Compositor_Release(_G.Wayland.Compositor);
// 			else Wayland_DestroyClientObject((vptr) _G.Wayland.Compositor);
// 		}
// 		if (_G.Wayland.Fixes) Wayland_Fixes_Destroy(_G.Wayland.Fixes);
// 		if (_G.Wayland.XdgWmBase)
// 			Wayland_XdgWmBase_Destroy(_G.Wayland.XdgWmBase);
// 		if (_G.Wayland.ZwpLinuxDmabufV1)
// 			Wayland_ZwpLinuxDmabufV1_Destroy(_G.Wayland.ZwpLinuxDmabufV1);
// 		if (_G.Wayland.ZwpRelativePointerManagerV1)
// 			Wayland_ZwpRelativePointerManagerV1_Destroy(
// 				_G.Wayland.ZwpRelativePointerManagerV1
// 			);

// 		Wayland_Disconnect();
// 	}

// 	Wayland_DestroyEventQueue(&_G.Wayland.EventQueue);

// 	Mem_Set(&_G.Wayland, 0, sizeof(wayland_state));
// }
