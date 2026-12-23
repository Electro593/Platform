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
#include "egl.h"
#include "gbm.h"

#include <linux.h>
#include <platform/linux/drm.h>
#include <platform/opengl.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <util/string.h>
#include <util/vector.h>
#include <wayland/polyfill/core.h>
#include <wayland/polyfill/stable_linux_dmabuf_v1.h>
#include <wayland/protocol/core.h>
#include <wayland/protocol/stable_linux_dmabuf_v1.h>
#include <wayland/protocol/stable_xdg_shell.h>
#include <wayland/wire.h>

static void
HandleDmabufFeedbackUpdate(
	unused zwp_linux_dmabuf_v1 * nonnull				  This,
	unused zwp_linux_dmabuf_v1_feedback_tracker * nonnull Tracker,
	void * nullable										  UserData
)
{
	surface_state *SurfaceState	  = UserData;
	SurfaceState->FeedbackUpdated = true;
}

static bool
ReinitGbm(
	display_state *State,
	surface_state *SurfaceState,
	s32			   Width,
	s32			   Height
)
{
	linux_drm_format		  Format   = 0;
	linux_drm_format_modifier Modifier = DRM_FORMAT_MOD_INVALID;
	if (SurfaceState->GbmWindow) {
		Format	 = SurfaceState->GbmWindow->Format;
		Modifier = SurfaceState->GbmWindow->Modifier;
		DeinitEglWindow(SurfaceState->EglWindow);
		DeinitGbmWindow(SurfaceState->GbmWindow);
		SurfaceState->GbmWindow = nullptr;
		SurfaceState->EglWindow = nullptr;
	}

	if (Format && !SurfaceState->FeedbackUpdated) {
		SurfaceState->GbmWindow = InitGbmWindow(
			State->Heap,
			State->GbmDevice,
			Width,
			Height,
			Format,
			Modifier
		);
		if (SurfaceState->GbmWindow) return true;
	}
	SurfaceState->FeedbackUpdated = false;

	auto FeedbackState = AcquireZwpLinuxDmabufFeedbackV1State(
		AssertNonnull(SurfaceState->Feedback)
	);

	ARRAY_LIST_FOREACH_PTR (
		&FeedbackState->Tranches,
		const zwp_linux_dmabuf_v1_tranche,
		Tranche,
		TI
	)
	{
		if (!Tranche->Device) continue;

		ARRAY_LIST_FOREACH (&Tranche->FormatTableIndices, u16) {
			Format = FeedbackState->FormatTable[It].Format;
			if (Format != DRM_FORMAT_XRGB8888) continue;

			SurfaceState->GbmWindow = InitGbmWindow(
				State->Heap,
				State->GbmDevice,
				Width,
				Height,
				Format,
				FeedbackState->FormatTable[It].Modifier
			);
			if (SurfaceState->GbmWindow) break;
		}

		if (SurfaceState->GbmWindow) break;
	}

	ReleaseZwpLinuxDmabufFeedbackV1State(AssertNonnull(SurfaceState->Feedback));

	return SurfaceState->GbmWindow;
}

static bool
ReinitBuffers(
	display_state *State,
	surface_state *SurfaceState,
	s32			   Width,
	s32			   Height
)
{
	if (!State->Egl) return false;
	if (!ReinitGbm(State, SurfaceState, Width, Height)) return false;

	SurfaceState->EglWindow = InitEglWindow(
		AssertNonnull(State->Egl),
		AssertNonnull(SurfaceState->GbmWindow)
	);
	if (!SurfaceState->EglWindow) return false;

	for (usize I = 0; I < 2; I++) {
		if (SurfaceState->Buffers[I])
			SurfaceState->Buffers[I]->Do->Destroy(SurfaceState->Buffers[I]);

		zwp_linux_buffer_params_v1 *BufferParams =
			CreateZwpLinuxDmabufV1BufferParams(AssertNonnull(State->Dmabuf));

		gbm_bo *Bo		   = SurfaceState->GbmWindow->BufferObjects[I];
		usize	PlaneCount = GbmBoGetPlaneCount(Bo);
		linux_drm_format_modifier Modifier = GbmBoGetModifier(Bo);
		for (usize PI = 0; PI < PlaneCount; PI++) {
			linux_fd Fd = GbmBoGetFdForPlane(Bo, PI);
			BufferParams->Do->Add(
				BufferParams,
				Fd,
				PI,
				GbmBoGetOffset(Bo, PI),
				GbmBoGetStrideForPlane(Bo, PI),
				Modifier >> 32,
				Modifier & 0xFFFFFFFF
			);
			LinuxClose(Fd);
		}

		SurfaceState->Buffers[I] = AssertNonnull(CreateZwpLinuxDmabufV1Buffer(
			BufferParams,
			GbmBoGetWidth(Bo),
			GbmBoGetHeight(Bo),
			GbmBoGetFormat(Bo),
			0
		));

		BufferParams->Do->Destroy(BufferParams);
	}

	return true;
}

static void HandleFrame(wl_callback * nonnull This, unused wl_uint Data);

static void
RenderFrame(display_state *State, surface_state *SurfaceState)
{
	wl_surface *Surface = SurfaceState->Surface;

	SurfaceState->FrameCallback			  = Surface->Do->Frame(Surface);
	SurfaceState->FrameCallback->On->Done = HandleFrame;
	SurfaceState->FrameCallback->UserData = SurfaceState;

	v2s32 Size = V2s32_MulS(
		SurfaceState->Config.Size,
		SurfaceState->PreferredBufferScale
	);

	OpenGL_Finish();
	u32 Index	  = SurfaceState->BackBufferIndex;
	u32 NextIndex = (Index + 1) % ARRAY_COUNT(SurfaceState->Buffers);
	SurfaceState->BackBufferIndex = NextIndex;

	if (SurfaceState->PendingResize) {
		SurfaceState->PendingResize = false;
		if (!ReinitBuffers(State, SurfaceState, Size.X, Size.Y)) {
			Surface->Display->Disconnect(Surface->Display);
			return;
		};
		_G.Updates |= WINDOW_RESIZED;
	}

	Surface->Do->Attach(Surface, SurfaceState->Buffers[Index], 0, 0);
	Surface->Do->DamageBuffer(Surface, 0, 0, Size.X, Size.Y);
	Surface->Do->SetBufferScale(Surface, SurfaceState->PreferredBufferScale);
	Surface->Do->SetBufferTransform(Surface, WL_OUTPUT_TRANSFORM_FLIPPED_180);
	Surface->Do->Commit(Surface);
	Surface->Display->Flush(Surface->Display, 0);

	OpenGL_BindFramebuffer(
		GL_FRAMEBUFFER,
		SurfaceState->EglWindow->FramebufferIds[NextIndex]
	);
}

static void
HandleFrame(wl_callback * nonnull This, unused wl_uint Data)
{
	surface_state *SurfaceState = This->UserData;

	u64 Value = 1;
	LinuxWrite(SurfaceState->FrameEvent, &Value, sizeof(Value));
}

static void
HandleSurfaceEnter(wl_surface * nonnull This, wl_output * nullable Output)
{
	surface_state *SurfaceState = This->UserData;
	if (!SurfaceState->Output) SurfaceState->Output = Output;
}

static void
HandleSurfaceLeave(wl_surface * nonnull This, wl_output * nullable Output)
{
	surface_state *SurfaceState = This->UserData;
	if (SurfaceState->Output == Output) SurfaceState->Output = nullptr;
}

static void
HandleSurfacePreferredBufferScale(wl_surface * nonnull This, wl_int Factor)
{
	surface_state *SurfaceState = This->UserData;
	if (Factor < 1) Factor = 1;
	SurfaceState->PendingResize |= SurfaceState->PreferredBufferScale != Factor;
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

static void
HandleXdgSurfaceConfigure(xdg_surface * nonnull This, wl_uint Serial)
{
	display_state *State		= This->Display->UserData;
	surface_state *SurfaceState = This->UserData;
	SurfaceState->PendingResize |=
		!V2s32_Eq(SurfaceState->Config.Size, SurfaceState->PendingConfig.Size);
	WlArrayFree(SurfaceState->Config.States);
	WlArrayFree(SurfaceState->Config.Capabilities);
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
	unused zwp_relative_pointer_v1 * nonnull This,
	unused wl_uint							 MicroTimeHigh,
	unused wl_uint							 MicroTimeLow,
	wl_fixed								 DeltaX,
	wl_fixed								 DeltaY,
	unused wl_fixed							 DeltaXUnaccel,
	unused wl_fixed							 DeltaYUnaccel
)
{ _G.CursorPos = V2s32_Add(_G.CursorPos, V2s32(DeltaX.Whole, -DeltaY.Whole)); }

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
		LinuxMMap(nullptr, Size, LINUX_PROT_READ, LINUX_MAP_PRIVATE, Fd, 0);
	LinuxClose(Fd);

	if ((usize) SeatState->KeymapData >= (usize) -LINUX_MAX_ERRNO) {
		SeatState->KeymapData = nullptr;
		SeatState->KeymapSize = 0;
		return;
	}

	// TODO Handle key events
}

static void
HandleKeyboardEnter(
	unused wl_keyboard * nonnull This,
	unused wl_uint				 Serial,
	unused wl_surface * nullable Surface,
	unused wl_array				 Keys
)
{
	_G.FocusState		= FOCUS_CLIENT;
	_G.CursorIsDisabled = true;	 // TODO: Properly capture cursor
								 // TODO: Keys
}

static void
HandleKeyboardLeave(
	unused wl_keyboard * nonnull This,
	unused wl_uint				 Serial,
	unused wl_surface * nullable Surface
)
{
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
			LinuxMUnmap(SeatState->KeymapData, SeatState->KeymapSize);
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
		wl_output		  *Shim	   = Output->CreateShim(Output);
		wl_output_tracker *Tracker = TrackWlOutput(Output, nullptr, nullptr);
		Shim->UserData			   = Tracker;
		HashMap_Add(&State->Globals, &Name, &Shim);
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
		zwp_linux_dmabuf_v1 *ZwpLinuxDmabufV1 =
			(void *) This->Do->Bind(This, Name, Interface, MIN(Version, 6));
		zwp_linux_dmabuf_v1 *Shim =
			ZwpLinuxDmabufV1->CreateShim(ZwpLinuxDmabufV1);
		State->Dmabuf		   = TrackZwpLinuxDmabufV1(ZwpLinuxDmabufV1);
		State->DefaultFeedback = TrackZwpLinuxDmabufFeedbackV1(
			AssertNonnull(State->Dmabuf),
			nullptr,
			nullptr,
			nullptr
		);
		Shim->UserData = State->Dmabuf;
		HashMap_Add(&State->Globals, &Name, &Shim);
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
		wl_output *Shim = Object;
		DestroyWlOutputTracker(Shim->UserData);
		Shim->Free(Shim);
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
	} else if (Global->Interface == ZwpLinuxDmabufV1Interface) {
		zwp_linux_dmabuf_v1 *Shim = Object;
		Assert(Shim->UserData == State->Dmabuf);
		DestroyZwpLinuxDmabufFeedbackV1Tracker(State->DefaultFeedback);
		DestroyZwpLinuxDmabufV1Tracker(AssertNonnull(State->Dmabuf));
		State->DefaultFeedback = nullptr;
		State->Dmabuf		   = nullptr;
		Shim->Free(Shim);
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
	unused wl_display * nonnull This,
	const wl_object * nullable	Object,
	wl_uint						Code,
	wl_string					Message
)
{
	if (Object)
		FPrintL(
			"[ERROR] [%d] [Wayland] object error in %s-v%u@%u: code %d: "
			"%s\n",
			LinuxGetTid(),
			Object->Interface->Name,
			Object->Version,
			Object->Id,
			Code,
			Message
		);
	else
		FPrintL(
			"[ERROR] [%d] [Wayland] error in destroyed object: code %d: "
			"%s\n",
			LinuxGetTid(),
			Code,
			Message
		);
	STOP;
}

static void
HandleClientError(
	unused const wl_display * nonnull This,
	const wl_object * nullable		  Object,
	wl_client_error					  Code,
	wl_string						  Message
)
{
	if (Object)
		FPrintL(
			"[ERROR] [%d] [Wayland] client error in %s-v%u@%u: %s: %s\n",
			LinuxGetTid(),
			Object->Interface->Name,
			Object->Version,
			Object->Id,
			WlClientErrorName(Code),
			Message
		);
	else
		FPrintL(
			"[ERROR] [%d] [Wayland] client error: %s: %s\n",
			LinuxGetTid(),
			WlClientErrorName(Code),
			Message
		);
	STOP;
}

static void
HandleClientDebug(
	unused const wl_display * nonnull	Display,
	wl_debug_kind						Kind,
	const wl_interface * nonnull		Interface,
	wl_uint								ObjectId,
	wl_uint								Version,
	const wl_interface_method * nonnull Method,
	wl_string							Args
)
{
	// FUTURE: Thread names
	FPrintL(
		"[DEBUG] [%d] [Wayland] %s: %s-v%u@%u.%s(%s)\n",
		LinuxGetTid(),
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
	_G.ExecutionState = EXECUTION_ENDED;
	return Display->IsConnected(Display) ? 0 : -1;
}

wl_display * nullable
CreateWaylandDisplay(heap * nonnull Heap)
{
	wl_display *Display = WlDisplay(nullptr);
	if (!Display) return nullptr;

	Display->OnClientError(Display, HandleClientError);
#ifdef _DEBUG
	Display->MaskDebug(Display, WL_DEBUG_METHOD);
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

	State->Registry->Queue->Sync(State->Registry->Queue, -1);
	State->Registry->Queue->Sync(State->Registry->Queue, -1);

	if (!State->Compositor
		|| !State->WmBase
		|| !State->Dmabuf
		|| !State->RelPtrMgr
		|| !Display->IsConnected(Display))
	{
		DestroyWaylandDisplay(Display);
		return nullptr;
	}

	auto FeedbackState = AcquireZwpLinuxDmabufFeedbackV1State(
		AssertNonnull(State->DefaultFeedback)
	);

	ARRAY_LIST_FOREACH_PTR (
		&FeedbackState->Tranches,
		const zwp_linux_dmabuf_v1_tranche,
		Tranche,
		TI
	)
	{
		if (!Tranche->Device) continue;
		if (!(Tranche->Flags
			  & ZWP_LINUX_DMABUF_FEEDBACK_V1_TRANCHE_FLAGS_SAMPLING))
			continue;

		linux_fd Fd = LinuxFcntl(Tranche->Device->Fd, LINUX_F_DUPFD_CLOEXEC, 0);
		if (Fd < 0) continue;

		gbm_device *GbmDevice = GbmCreateDevice(Fd);
		if (!GbmDevice) {
			LinuxClose(Fd);
			continue;
		}
		State->GbmDevice = GbmDevice;

		State->Egl = InitEgl(State->Heap, State->GbmDevice);
		if (!State->Egl) {
			GbmDeviceDestroy(State->GbmDevice);
			State->GbmDevice = nullptr;
			LinuxClose(Fd);
			continue;
		}

		break;
	}

	ReleaseZwpLinuxDmabufFeedbackV1State(AssertNonnull(State->DefaultFeedback));

	if (!State->Egl
		|| !Platform_CreateThread(&State->EventThread, HandleEvents, Display))
	{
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

	if (State->EventThread.PThread) Platform_JoinThread(State->EventThread);
	if (State->Egl) DeinitEgl(State->Egl);

	if (State->Fixes)
		State->Fixes->Do->DestroyRegistry(State->Fixes, State->Registry);
	else State->Registry->Free(State->Registry);

	HASHMAP_FOREACH_VALUE (&State->Globals, wl_object *)
		DestroyGlobal(AssertNonnull(Display), It);

	if (State->GbmDevice) {
		linux_fd Fd = GbmDeviceGetFd(State->GbmDevice);
		GbmDeviceDestroy(State->GbmDevice);
		LinuxClose(Fd);
	}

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

	linux_fd EventFd = LinuxEventFd2(1, LINUX_EFD_CLOEXEC);
	if (EventFd < 0) return nullptr;

	display_state *State = Display->UserData;
	wl_queue	  *Queue = Display->CreateQueue(Display);

	if (Width <= 0) Width = 800;
	if (Height <= 0) Height = 600;

	wl_compositor *CompShim = State->Compositor->CreateShim(State->Compositor);
	CompShim->LinkQueue(CompShim, Queue);
	wl_surface *Surface				  = CompShim->Do->CreateSurface(CompShim);
	Surface->On->Enter				  = HandleSurfaceEnter;
	Surface->On->Leave				  = HandleSurfaceLeave;
	Surface->On->PreferredBufferScale = HandleSurfacePreferredBufferScale;
	Surface->On->PreferredBufferTransform =
		HandleSurfacePreferredBufferTransform;
	surface_state *SurfaceState =
		Heap_AllocateA(State->Heap, sizeof(surface_state));
	*SurfaceState = (surface_state){
		.Surface			  = Surface,
		.FrameEvent			  = EventFd,
		.PendingResize		  = true,
		.PreferredBufferScale = 1,
		.Config				  = {.Size = V2s32(Width, Height)}
	};
	SurfaceState->PendingConfig = SurfaceState->Config;
	Surface->UserData			= SurfaceState;
	CompShim->Free(CompShim);

	SurfaceState->Feedback = TrackZwpLinuxDmabufFeedbackV1(
		AssertNonnull(State->Dmabuf),
		Surface,
		HandleDmabufFeedbackUpdate,
		SurfaceState
	);

	xdg_wm_base *WmBaseShim = State->WmBase->CreateShim(State->WmBase);
	WmBaseShim->LinkQueue(WmBaseShim, Queue);
	xdg_surface *XdgSurface = SurfaceState->XdgSurface =
		State->WmBase->Do->GetXdgSurface(WmBaseShim, Surface);
	XdgSurface->On->Configure = HandleXdgSurfaceConfigure;
	XdgSurface->UserData	  = SurfaceState;
	WmBaseShim->Free(WmBaseShim);

	xdg_toplevel *XdgToplevel = SurfaceState->XdgToplevel =
		XdgSurface->Do->GetToplevel(XdgSurface);
	XdgToplevel->On->Configure		 = HandleXdgToplevelConfigure;
	XdgToplevel->On->Close			 = HandleXdgToplevelClose;
	XdgToplevel->On->ConfigureBounds = HandleXdgToplevelConfigureBounds;
	XdgToplevel->On->WmCapabilities	 = HandleXdgToplevelWmCapabilities;
	XdgToplevel->Do->SetTitle(XdgToplevel, Title);
	XdgToplevel->Do->SetAppId(XdgToplevel, Title);
	XdgToplevel->UserData = SurfaceState;

	Surface->Do->Commit(Surface);
	Queue->Sync(Queue, -1);
	Queue->Merge(Queue, nullptr);

	SwapWaylandBuffers(Surface);
	return Surface;
}

void
DestroyWaylandSurface(wl_surface * nullable Surface)
{
	if (!Surface) return;
	surface_state *SurfaceState = Surface->UserData;

	u64 Value = 1;
	LinuxWrite(SurfaceState->FrameEvent, &Value, sizeof(Value));
	LinuxClose(SurfaceState->FrameEvent);

	DestroyZwpLinuxDmabufFeedbackV1Tracker(SurfaceState->Feedback);

	if (SurfaceState->FrameCallback)
		SurfaceState->FrameCallback->Free(SurfaceState->FrameCallback);
	if (SurfaceState->XdgToplevel)
		SurfaceState->XdgToplevel->Do->Destroy(SurfaceState->XdgToplevel);
	if (SurfaceState->XdgSurface)
		SurfaceState->XdgSurface->Do->Destroy(SurfaceState->XdgSurface);

	for (usize I = 0; I < ARRAY_COUNT(SurfaceState->Buffers); I++)
		if (SurfaceState->Buffers[I])
			SurfaceState->Buffers[I]->Do->Destroy(SurfaceState->Buffers[I]);

	DeinitEglWindow(SurfaceState->EglWindow);
	DeinitGbmWindow(SurfaceState->GbmWindow);

	WlArrayFree(SurfaceState->PendingConfig.States);
	WlArrayFree(SurfaceState->PendingConfig.Capabilities);
	WlArrayFree(SurfaceState->Config.States);
	WlArrayFree(SurfaceState->Config.Capabilities);
	Heap_FreeA(SurfaceState);
	Surface->Do->Destroy(Surface);
}

void
SwapWaylandBuffers(wl_surface * nonnull Surface)
{
	display_state *State		= Surface->Display->UserData;
	surface_state *SurfaceState = Surface->UserData;

	u64 Value = 0;
	while (!Value) LinuxRead(SurfaceState->FrameEvent, &Value, sizeof(Value));

	RenderFrame(State, SurfaceState);
}
