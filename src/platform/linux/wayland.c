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
#include "drm.h"
#include "egl.h"
#include "gbm.h"

#include <platform/linux.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <util/string.h>
#include <util/vector.h>
#include <wayland/core.h>
#include <wayland/protocol/core.h>
#include <wayland/protocol/stable-linux-dmabuf-v1.h>
#include <wayland/protocol/stable-xdg-shell.h>
#include <wayland/wire.h>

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

static void
HandleFrame(wl_callback * nonnull This, wl_uint Data)
{
	(void) Data;
	surface_state *SurfaceState = This->UserData;

	wl_surface	*Surface  = SurfaceState->Surface;
	wl_callback *Callback = Surface->Do->Frame(Surface);
	Callback->On->Done	  = HandleFrame;

	if (SurfaceState->PendingResize) {
		SurfaceState->PendingResize = false;

		// 	if (!_G.Wayland.DrmFormat) goto error;

		// 	Wayland_ZwpLinuxDmabufFeedbackV1_Destroy(Feedback);
		// 	Feedback = NULL;

		// 	usize BufferSize = 4 * Width * Height;

		// 	wayland_zwp_linux_buffer_params_v1 *BufferParams[2];
		// 	for (usize I = 0; I < 2; I++) {
		// 		BufferParams[I] =
		// 			Wayland_ZwpLinuxDmabufV1_CreateParams(_G.Wayland.ZwpLinuxDmabufV1);
		// 		BufferParams[I]->Created =
		// Wayland_ZwpLinuxBufferParamsV1_Created; 		BufferParams[I]->Failed
		// = Wayland_ZwpLinuxBufferParamsV1_Failed;
		// Wayland_LinkEventQueue((vptr) BufferParams[I],
		// &_G.Wayland.EventQueue);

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

		// 	Wayland_SyncAndHandleEvents();

		// 	for (usize I = 0; I < 2; I++)
		// 		Wayland_ZwpLinuxBufferParamsV1_Destroy(BufferParams[I]);
		// TODO

		// 	b08 GbmStatus = Gbm_Init(
		// 		_G.Wayland.DrmFd,
		// 		Width,
		// 		Height,
		// 		_G.Wayland.DrmFormat,
		// 		_G.Wayland.DrmFormatModifier,
		// 		&_G.Wayland.Gbm
		// 	);

		// 	if (!GbmStatus) goto error;

		// 	if (!Egl_Init(&_G.Wayland.Gbm, _G.Heap, &_G.Wayland.Egl)) goto
		// error;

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
	}

	// u32 Index				= Window->BackBufferIndex;
	// u32 NextIndex			= (Index + 1) % 2;
	// Window->BackBufferIndex = NextIndex;

	// OpenGL_Finish();

	// Wayland_Surface_Attach(Window->Surface, Window->Buffers[Index], 0, 0);
	// Wayland_Surface_DamageBuffer(
	// 	Window->Surface,
	// 	0,
	// 	0,
	// 	Window->Width,
	// 	Window->Height
	// );
	// Wayland_Surface_SetBufferTransform(
	// 	Window->Surface,
	// 	WAYLAND_OUTPUT_TRANSFORM_FLIPPED_180
	// );
	// Wayland_Surface_Commit(Window->Surface);

	// OpenGL_BindFramebuffer(
	// 	GL_FRAMEBUFFER,
	// 	_G.Wayland.Egl.FramebufferIds[NextIndex]
	// );
}

static void
HandleSurfacePreferredBufferScale(wl_surface * nonnull This, wl_int Factor)
{
	surface_state *SurfaceState		   = This->UserData;
	SurfaceState->PreferredBufferScale = Factor;
}

static void
HandleSurfacePreferredBufferTransform(
	wl_surface * nonnull This,
	wl_output_transform	 Transform
)
{
	surface_state *SurfaceState			   = This->UserData;
	SurfaceState->PreferredBufferTransform = Transform;
}

static bool
MapLegacyFmtMods(display_state * nonnull State)
{
	if (State->Dmabuf->Version >= 4) return true;
	HashMap_Free(&State->LegacyFmtModMap);

	State->LegacyFmtModFd = Sys_MemFdCreate("", SYS_MFD_CLOEXEC);
	if (State->LegacyFmtModFd < 0) return false;

	State->LegacyFmtModCount = State->LegacyFmtModMap.EntryCount;
	usize DataSize = State->LegacyFmtModCount * sizeof(buffer_fmt_mod);

	s32 Result = Sys_FTruncate(State->LegacyFmtModFd, DataSize);
	if (Result < 0) {
		Sys_Close(State->LegacyFmtModFd);
		State->LegacyFmtModFd = Result;
		return false;
	}

	State->LegacyFmtMods = Sys_MMap(
		nullptr,
		DataSize,
		SYS_PROT_READ,
		SYS_MAP_SHARED,
		State->LegacyFmtModFd,
		0
	);
	if ((usize) State->LegacyFmtMods >= (usize) -SYS_MAX_ERRNO) {
		Sys_Close(State->LegacyFmtModFd);
		State->LegacyFmtModFd = Result;
		return false;
	}

	HASHMAP_FOREACH_KEY (&State->LegacyFmtModMap, buffer_fmt_mod)
		State->LegacyFmtMods[Index] = It;

	return true;
}

static void
InitBufferFeedback(
	display_state * nonnull	  State,
	buffer_feedback * nonnull Feedback
)
{
	*Feedback = (buffer_feedback){};
	if (State->Dmabuf->Version >= 4 || State->LegacyFmtModFd < 0) return;

	void *Data = Sys_MMap(
		nullptr,
		State->LegacyFmtModCount * sizeof(buffer_fmt_mod),
		SYS_PROT_READ,
		SYS_MAP_SHARED,
		State->LegacyFmtModFd,
		0
	);
	if ((usize) Data >= (usize) -SYS_MAX_ERRNO) return;

	Feedback->FmtModCount = State->LegacyFmtModCount;
	Feedback->FmtMods	  = Data;

	drm_node		  *Node;
	drm_node_iterator *Iter = IterateDrmNodes(State->Heap, nullptr);
	while ((Node = NextDrmNode(Iter))) {
		if (DrmNodeType(Node) != SYS_DRM_TYPE_RENDER) continue;

		buffer_tranche Tranche = {
			.Device		   = Node,
			.FmtModIndices = ArrayList_Init(
				State->Heap,
				sizeof(u16),
				State->LegacyFmtModCount
			),
			.Flags = ZWP_LINUX_DMABUF_FEEDBACK_V1_TRANCHE_FLAGS_SAMPLING
		};

		for (u16 I = 0; I < State->LegacyFmtModCount; I++)
			ArrayList_Push(&Tranche.FmtModIndices, &I);

		ArrayList_Push(&State->DefaultFeedback.Tranches, &Tranche);
	}
	FreeDrmNodeIterator(Iter);
}

static void
DestroyBufferFeedback(buffer_feedback * nonnull Feedback)
{
	if (Feedback->FmtMods)
		Sys_MUnmap(
			Feedback->FmtMods,
			Feedback->FmtModCount * sizeof(buffer_fmt_mod)
		);

	FreeDrmNode(Feedback->MainDevice);
	FreeDrmNode(Feedback->PartialTranche.Device);
	ArrayList_Free(&Feedback->PartialTranche.FmtModIndices);

	ARRAY_LIST_FOREACH (&Feedback->Tranches, buffer_tranche) {
		FreeDrmNode(Feedback->PartialTranche.Device);
		ArrayList_Free(&It.FmtModIndices);
	}

	ArrayList_Free(&Feedback->Tranches);
	if (Feedback->Feedback) Feedback->Feedback->Do->Destroy(Feedback->Feedback);
}

static void
HandleDmabufFeedbackFormatTable(
	zwp_linux_dmabuf_feedback_v1 * nonnull This,
	wl_file								   Fd,
	wl_uint								   Size
)
{
	buffer_feedback *Feedback = This->UserData;

	if (Feedback->FmtMods)
		Sys_MUnmap(
			Feedback->FmtMods,
			Feedback->FmtModCount * sizeof(buffer_fmt_mod)
		);

	Feedback->FmtModCount = Size / sizeof(buffer_fmt_mod);
	Feedback->FmtMods =
		Sys_MMap(nullptr, Size, SYS_PROT_READ, SYS_MAP_PRIVATE, Fd, 0);

	if ((usize) Feedback->FmtMods >= (usize) -SYS_MAX_ERRNO)
		Feedback->FmtMods = nullptr;

	Sys_Close(Fd);
}

static void
HandleDmabufFeedbackMainDevice(
	zwp_linux_dmabuf_feedback_v1 * nonnull This,
	wl_array							   Device
)
{
	display_state	*State	  = This->Display->UserData;
	buffer_feedback *Feedback = This->UserData;

	sys_dev Dev = 0;
	Mem_Cpy(&Dev, Device.Data, MIN(Device.Size, sizeof(sys_dev)));

	FreeDrmNode(Feedback->MainDevice);
	Feedback->MainDevice = OpenDrmRenderNodeFromDevice(State->Heap, Dev);
}

static void
HandleDmabufFeedbackTrancheTargetDevice(
	zwp_linux_dmabuf_feedback_v1 * nonnull This,
	wl_array							   Device
)
{
	display_state	*State	  = This->Display->UserData;
	buffer_feedback *Feedback = This->UserData;

	sys_dev Dev = 0;
	Mem_Cpy(&Dev, Device.Data, MIN(Device.Size, sizeof(sys_dev)));

	FreeDrmNode(Feedback->PartialTranche.Device);
	Feedback->PartialTranche.Device =
		OpenDrmRenderNodeFromDevice(State->Heap, Dev);
}

static void
HandleDmabufFeedbackTrancheFormats(
	zwp_linux_dmabuf_feedback_v1 * nonnull This,
	wl_array							   Indices
)
{
	display_state	*State	  = This->Display->UserData;
	buffer_feedback *Feedback = This->UserData;

	usize IndexCount = Indices.Size / sizeof(u16);
	u16	 *Values	 = (u16 *) Indices.Data;

	if (!Feedback->PartialTranche.FmtModIndices.Data)
		Feedback->PartialTranche.FmtModIndices =
			ArrayList_Init(State->Heap, sizeof(u16), IndexCount);

	for (usize I = 0; I < IndexCount; I++)
		ArrayList_Push(&Feedback->PartialTranche.FmtModIndices, &Values[I]);
}

static void
HandleDmabufFeedbackTrancheFlags(
	zwp_linux_dmabuf_feedback_v1 * nonnull	   This,
	zwp_linux_dmabuf_feedback_v1_tranche_flags Flags
)
{
	buffer_feedback *Feedback	   = This->UserData;
	Feedback->PartialTranche.Flags = Flags;
}

static void
HandleDmabufFeedbackTrancheDone(zwp_linux_dmabuf_feedback_v1 * nonnull This)
{
	buffer_feedback *Feedback = This->UserData;

	if (Feedback->IsDone) {
		Feedback->IsDone = false;

		ARRAY_LIST_FOREACH (&Feedback->Tranches, buffer_tranche) {
			FreeDrmNode(It.Device);
			ArrayList_Free(&It.FmtModIndices);
		}

		ArrayList_Reset(&Feedback->Tranches);
	}

	ArrayList_Push(&Feedback->Tranches, &Feedback->PartialTranche);
	Feedback->PartialTranche = (buffer_tranche){};
}

static void
HandleDmabufFeedbackDone(zwp_linux_dmabuf_feedback_v1 * nonnull This)
{
	buffer_feedback *Feedback = This->UserData;
	Feedback->IsDone		  = true;

	if (Feedback->MainDevice) {
		ARRAY_LIST_FOREACH_PTR (&Feedback->Tranches, buffer_tranche) {
			if (!DrmDevicesAreEqual(Feedback->MainDevice, It->Device)) continue;
			It->Flags |= ZWP_LINUX_DMABUF_FEEDBACK_V1_TRANCHE_FLAGS_SAMPLING;
		}
		FreeDrmNode(Feedback->MainDevice);
		Feedback->MainDevice = nullptr;
	}
}

static void
HandleDmabufFormat(zwp_linux_dmabuf_v1 * nonnull This, sys_drm_format Format)
{
	display_state *State = This->Display->UserData;
	HashMap_Set(
		&State->LegacyFmtModMap,
		&(buffer_fmt_mod){Format, DRM_FORMAT_MOD_INVALID},
		nullptr,
		nullptr,
		nullptr
	);
}

static void
HandleDmabufModifier(
	zwp_linux_dmabuf_v1 * nonnull This,
	sys_drm_format				  Format,
	wl_uint						  ModifierHigh,
	wl_uint						  ModifierLow
)
{
	display_state *State = This->Display->UserData;
	HashMap_Set(
		&State->LegacyFmtModMap,
		&(buffer_fmt_mod){Format, (u64) ModifierHigh << 32 | ModifierLow},
		nullptr,
		nullptr,
		nullptr
	);
}

static void
HandleXdgSurfaceConfigure(xdg_surface * nonnull This, wl_uint Serial)
{
	display_state *State		= This->Display->UserData;
	surface_state *SurfaceState = This->UserData;
	SurfaceState->PendingResize |=
		!V2s32_Eq(SurfaceState->Config.Size, SurfaceState->PendingConfig.Size);
	SurfaceState->Config = SurfaceState->PendingConfig;
	SurfaceState->Config.States =
		WlArrayClone(State->Heap, SurfaceState->Config.States);
	SurfaceState->Config.Capabilities =
		WlArrayClone(State->Heap, SurfaceState->Config.Capabilities);

	This->Do->AckConfigure(This, Serial);
}

static void
HandleXdgToplevelConfigure(
	xdg_toplevel * nonnull This,
	wl_int				   Width,
	wl_int				   Height,
	wl_array			   States
)
{
	display_state *State		= This->Display->UserData;
	surface_state *SurfaceState = This->UserData;
	if (Width && Height)
		SurfaceState->PendingConfig.Size = V2s32(Width, Height);
	WlArrayFree(SurfaceState->PendingConfig.States);
	SurfaceState->PendingConfig.States = WlArrayClone(State->Heap, States);
}

static void
HandleXdgToplevelClose(xdg_toplevel * nonnull This)
{
	surface_state *SurfaceState = This->UserData;
	DestroyWaylandSurface(SurfaceState->Surface);
}

static void
HandleXdgToplevelConfigureBounds(
	xdg_toplevel * nonnull This,
	wl_int				   Width,
	wl_int				   Height
)
{
	surface_state *SurfaceState		   = This->UserData;
	SurfaceState->PendingConfig.Bounds = V2s32(Width, Height);
}

static void
HandleXdgToplevelWmCapabilities(
	xdg_toplevel * nonnull This,
	wl_array			   Capabilities
)
{
	display_state *State		= This->Display->UserData;
	surface_state *SurfaceState = This->UserData;
	WlArrayFree(SurfaceState->PendingConfig.Capabilities);
	SurfaceState->PendingConfig.Capabilities =
		WlArrayClone(State->Heap, Capabilities);
}

static void
HandleXdgWmBasePing(xdg_wm_base * nonnull This, wl_uint Serial)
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
	(void) This, (void) MicroTimeHigh, (void) MicroTimeLow,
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
	(void) This, (void) Serial, (void) Surface, (void) Keys;
	_G.FocusState		= FOCUS_CLIENT;
	_G.CursorIsDisabled = true;	 // TODO: Properly capture cursor
								 // TODO: Keys
}

static void
HandleKeyboardLeave(
	wl_keyboard * nonnull This,
	wl_uint				  Serial,
	wl_surface * nullable Surface
)
{
	(void) This, (void) Serial, (void) Surface;
	_G.FocusState = FOCUS_NONE;
	Mem_Set(_G.Keys, 0, sizeof(_G.Keys));
	Mem_Set(_G.Buttons, 0, sizeof(_G.Buttons));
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
	Heap_FreeA(SeatState->Name.Text);
	SeatState->Name = HString(State->Heap, Name);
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
			(void *) This->Do->Bind(This, Name, Interface, MIN(Version, 7));
		HashMap_Add(&State->Globals, &Name, &State->Compositor);
	} else if (Interface == WlFixesInterface) {
		State->Fixes =
			(void *) This->Do->Bind(This, Name, Interface, MIN(Version, 2));
		HashMap_Add(&State->Globals, &Name, &State->Fixes);
	} else if (Interface == WlOutputInterface) {
		wl_output *Output =
			(void *) This->Do->Bind(This, Name, Interface, MIN(Version, 4));
		Output = WlOutputInit(Output, State->Heap);
		HashMap_Add(&State->Globals, &Name, &Output);
	} else if (Interface == WlSeatInterface) {
		wl_seat *Seat =
			(void *) This->Do->Bind(This, Name, Interface, MIN(Version, 11));
		Seat->On->Capabilities = HandleSeatCapabilities;
		Seat->On->Name		   = HandleSeatName;
		seat_state *SeatState = Heap_AllocateA(State->Heap, sizeof(seat_state));
		*SeatState			  = (seat_state){.Seat = Seat};
		Seat->UserData		  = SeatState;
		HashMap_Add(&State->Globals, &Name, &Seat);
	} else if (Interface == XdgWmBaseInterface) {
		State->WmBase =
			(void *) This->Do->Bind(This, Name, Interface, MIN(Version, 1));
		State->WmBase->On->Ping = HandleXdgWmBasePing;
		HashMap_Add(&State->Globals, &Name, &State->WmBase);
	} else if (Interface == ZwpLinuxDmabufV1Interface) {
		State->Dmabuf =
			(void *) This->Do->Bind(This, Name, Interface, MIN(Version, 6));
		if (State->Dmabuf->Version < 4) {
			State->Dmabuf->On->Format	= HandleDmabufFormat;
			State->Dmabuf->On->Modifier = HandleDmabufModifier;
			State->LegacyFmtModMap =
				HashMap_Init(State->Heap, sizeof(buffer_fmt_mod), 0);
			This->Display->Sync(This->Display, -1);
		}
		HashMap_Add(&State->Globals, &Name, &State->Dmabuf);
	} else if (Interface == ZwpRelativePointerManagerV1Interface) {
		State->RelPtrMgr =
			(void *) This->Do->Bind(This, Name, Interface, MIN(Version, 1));
		HashMap_Add(&State->Globals, &Name, &State->RelPtrMgr);
	}
}

static void
DestroyGlobal(wl_display * nonnull Display, wl_object * nonnull Global)
{
	display_state *State  = Display->UserData;
	void		  *Object = Global;

	if (Object == State->Compositor) {
		if (State->Compositor->Version >= 7)
			State->Compositor->Do->Release(State->Compositor);
		else State->Compositor->Free(State->Compositor);
		State->Compositor = nullptr;
	} else if (Object == State->Fixes) {
		State->Fixes->Do->Destroy(State->Fixes);
		State->Fixes = nullptr;
	} else if (Global->Interface == WlOutputInterface) {
		WlOutputDestroy(Object);
	} else if (Global->Interface == WlSeatInterface) {
		wl_seat *Seat = Object;
		HandleSeatCapabilities(Seat, 0);
		seat_state *SeatState = Seat->UserData;
		Heap_FreeA(SeatState->Name.Text);
		Heap_FreeA(SeatState);
		if (Seat->Version >= 5) Seat->Do->Release(Seat);
		else Seat->Free(Seat);
	} else if (Object == State->WmBase) {
		State->WmBase->Do->Destroy(State->WmBase);
		State->WmBase = nullptr;
	} else if (Object == State->Dmabuf) {
		if (State->LegacyFmtModFd >= 0) {
			Sys_Close(State->LegacyFmtModFd);
			Sys_MUnmap(
				State->LegacyFmtMods,
				State->LegacyFmtModCount * sizeof(buffer_fmt_mod)
			);
		}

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

	void *Global;
	bool  Removed = HashMap_Remove(&State->Globals, &Name, nullptr, &Global);

	if (Removed && Global != State->Fixes) DestroyGlobal(This->Display, Global);

	if (State->Fixes && State->Fixes->Version >= 2)
		State->Fixes->Do->AckGlobalRemove(State->Fixes, This, Name);

	if (Removed && Global == State->Fixes) DestroyGlobal(This->Display, Global);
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
	return Display->IsConnected(Display) ? 0 : -1;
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

	if (!State->Compositor
		|| !State->WmBase
		|| !State->Dmabuf
		|| !State->RelPtrMgr
		|| !Display->IsConnected(Display))
	{
		DestroyWaylandDisplay(Display);
		return nullptr;
	}

	MapLegacyFmtMods(State);
	InitBufferFeedback(State, &State->DefaultFeedback);
	if (State->Dmabuf->Version >= 4) {
		zwp_linux_dmabuf_feedback_v1 *Feedback =
			State->Dmabuf->Do->GetDefaultFeedback(State->Dmabuf);
		Feedback->On->Done		  = HandleDmabufFeedbackDone;
		Feedback->On->FormatTable = HandleDmabufFeedbackFormatTable;
		Feedback->On->MainDevice  = HandleDmabufFeedbackMainDevice;
		Feedback->On->TrancheDone = HandleDmabufFeedbackTrancheDone;
		Feedback->On->TrancheTargetDevice =
			HandleDmabufFeedbackTrancheTargetDevice;
		Feedback->On->TrancheFormats	= HandleDmabufFeedbackTrancheFormats;
		Feedback->On->TrancheFlags		= HandleDmabufFeedbackTrancheFlags;
		Feedback->UserData				= &State->DefaultFeedback;
		State->DefaultFeedback.Feedback = Feedback;
		Display->Sync(Display, -1);
	}

	ARRAY_LIST_FOREACH (&State->DefaultFeedback.Tranches, buffer_tranche) {
		if (!(It.Flags & ZWP_LINUX_DMABUF_FEEDBACK_V1_TRANCHE_FLAGS_SAMPLING))
			continue;
		State->Egl = InitEgl(State->Heap, It.Device);
		if (State->Egl) break;
	}

	b08 Success =
		Platform_CreateThread(&State->EventThread, HandleEvents, Display);
	if (!Success) {
		DestroyWaylandDisplay(Display);
		return nullptr;
	}

	return Display;
}

void
DestroyWaylandDisplay(wl_display * nullable Display)
{
	if (!Display) return;
	display_state *State = Display->UserData;

	Display->Disconnect(Display);
	Platform_JoinThread(State->EventThread);

	if (State->Fixes)
		State->Fixes->Do->DestroyRegistry(State->Fixes, State->Registry);
	else State->Registry->Free(State->Registry);

	HASHMAP_FOREACH_VALUE (&State->Globals, wl_object *)
		DestroyGlobal(Display, It);

	DestroyBufferFeedback(&State->DefaultFeedback);

	DeinitEgl(State->Egl);

	HashMap_Free(&State->Globals);
	Heap_FreeA(State);
	Display->Free(Display);
}

wl_surface * nullable
CreateWaylandSurface(
	wl_display * nonnull Display,
	string				 Title,
	s32					 Width,
	s32					 Height
)
{
	if (!Display->IsConnected(Display)) return nullptr;
	display_state *State = Display->UserData;
	wl_queue	  *Queue = Display->CreateQueue(Display);

	Title = FStringL("%s\0", Title);

	wl_compositor *CompShim = State->Compositor->CreateShim(State->Compositor);
	CompShim->LinkQueue(CompShim, Queue);
	wl_surface *Surface				  = CompShim->Do->CreateSurface(CompShim);
	Surface->On->PreferredBufferScale = HandleSurfacePreferredBufferScale;
	Surface->On->PreferredBufferTransform =
		HandleSurfacePreferredBufferTransform;
	surface_state *SurfaceState =
		Heap_AllocateA(State->Heap, sizeof(surface_state));
	*SurfaceState = (surface_state){
		.Surface	   = Surface,
		.PendingResize = true,
		.Config		   = {.Size = V2s32(MAX(Width, 0), MAX(Height, 0))}
	};
	Surface->UserData = &SurfaceState;
	CompShim->Free(CompShim);

	InitBufferFeedback(State, &SurfaceState->Feedback);
	if (State->Dmabuf->Version >= 4) {
		zwp_linux_dmabuf_feedback_v1 *Feedback =
			State->Dmabuf->Do->GetSurfaceFeedback(
				State->Dmabuf,
				SurfaceState->Surface
			);
		Feedback->On->Done		  = HandleDmabufFeedbackDone;
		Feedback->On->FormatTable = HandleDmabufFeedbackFormatTable;
		Feedback->On->MainDevice  = HandleDmabufFeedbackMainDevice;
		Feedback->On->TrancheDone = HandleDmabufFeedbackTrancheDone;
		Feedback->On->TrancheTargetDevice =
			HandleDmabufFeedbackTrancheTargetDevice;
		Feedback->On->TrancheFormats	= HandleDmabufFeedbackTrancheFormats;
		Feedback->On->TrancheFlags		= HandleDmabufFeedbackTrancheFlags;
		SurfaceState->Feedback.Feedback = Feedback;
		Feedback->UserData				= &SurfaceState->Feedback;
	}

	xdg_surface *XdgSurface = SurfaceState->XdgSurface =
		State->WmBase->Do->GetXdgSurface(State->WmBase, Surface);
	XdgSurface->On->Configure = HandleXdgSurfaceConfigure;
	XdgSurface->UserData	  = SurfaceState;

	xdg_toplevel *XdgToplevel = SurfaceState->XdgToplevel =
		XdgSurface->Do->GetToplevel(XdgSurface);
	XdgToplevel->On->Configure		 = HandleXdgToplevelConfigure;
	XdgToplevel->On->Close			 = HandleXdgToplevelClose;
	XdgToplevel->On->ConfigureBounds = HandleXdgToplevelConfigureBounds;
	XdgToplevel->On->WmCapabilities	 = HandleXdgToplevelWmCapabilities;
	XdgToplevel->Do->SetTitle(XdgToplevel, Title);
	XdgToplevel->Do->SetAppId(XdgToplevel, Title);
	XdgToplevel->UserData = SurfaceState;

	if (Width <= 0 || Height <= 0) XdgToplevel->Do->SetMaximized(XdgToplevel);

	Surface->Do->Commit(Surface);
	Queue->Merge(Queue, nullptr);
	return Surface;
}

void
DestroyWaylandSurface(wl_surface * nullable Surface)
{
	if (!Surface) return;

	surface_state *SurfaceState = Surface->UserData;

	DestroyBufferFeedback(&SurfaceState->Feedback);

	if (SurfaceState->XdgToplevel)
		SurfaceState->XdgToplevel->Do->Destroy(SurfaceState->XdgToplevel);
	if (SurfaceState->XdgSurface)
		SurfaceState->XdgSurface->Do->Destroy(SurfaceState->XdgSurface);

	DeinitEglWindow(SurfaceState->EglWindow);
	DeinitGbmWindow(SurfaceState->GbmWindow);

	WlArrayFree(SurfaceState->PendingConfig.States);
	WlArrayFree(SurfaceState->PendingConfig.Capabilities);
	WlArrayFree(SurfaceState->Config.States);
	WlArrayFree(SurfaceState->Config.Capabilities);
	Heap_FreeA(SurfaceState);
	Surface->Do->Destroy(Surface);
}
