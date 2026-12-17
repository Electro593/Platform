/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "core.h"

#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>
#include <util/vector.h>
#include <wayland/polyfill/core.h>
#include <wayland/protocol/core.h>
#include <wayland/wire.h>

static void
HandleWlOutputGeometry(
	wl_output * nonnull This,
	wl_int				X,
	wl_int				Y,
	wl_int				PhysicalWidth,
	wl_int				PhysicalHeight,
	wl_output_subpixel	Subpixel,
	wl_string			Make,
	wl_string			Model,
	wl_output_transform Transform
)
{
	wl_output_tracker *Tracker = This->UserData;
	wl_output_state	  *State   = &Tracker->Pending;
	if (This->Version < 2) {
		AcquireWlOutputState(Tracker);
		State = &Tracker->State;
	}
	Heap_FreeA(State->Make.Text);
	Heap_FreeA(State->Model.Text);
	State->Make			= HString(Tracker->Heap, Make);
	State->Model		= HString(Tracker->Heap, Model);
	State->Position		= V2s32(X, Y);
	State->PhysicalSize = V2s32(PhysicalWidth, PhysicalHeight);
	State->Subpixel		= Subpixel;
	State->Transform	= Transform;
	if (This->Version < 2) {
		ReleaseWlOutputState(Tracker);
		if (Tracker->OnUpdate)
			Tracker->OnUpdate(This, Tracker, Tracker->UserData);
	}
}

static void
HandleWlOutputMode(
	wl_output * nonnull This,
	wl_output_mode		Flags,
	wl_int				Width,
	wl_int				Height,
	wl_int				Refresh
)
{
	wl_output_tracker *Tracker = This->UserData;
	wl_output_state	  *State   = &Tracker->Pending;
	if (!(Flags & WL_OUTPUT_MODE_CURRENT)) return;
	if (This->Version < 2) {
		AcquireWlOutputState(Tracker);
		State = &Tracker->State;
	}
	State->Mode			= Flags;
	State->HardwareSize = V2s32(Width, Height);
	State->RefreshRate	= Refresh;
	if (This->Version < 2) {
		ReleaseWlOutputState(Tracker);
		if (Tracker->OnUpdate)
			Tracker->OnUpdate(This, Tracker, Tracker->UserData);
	}
}

static void
HandleWlOutputDone(wl_output * nonnull This)
{
	wl_output_tracker *Tracker = This->UserData;
	AcquireWlOutputState(Tracker);
	wl_output_state *State = &Tracker->State;
	Heap_FreeA(State->Name.Text);
	Heap_FreeA(State->Description.Text);
	Heap_FreeA(State->Make.Text);
	Heap_FreeA(State->Model.Text);
	*State			   = Tracker->Pending;
	State->Name		   = HString(Tracker->Heap, State->Name);
	State->Description = HString(Tracker->Heap, State->Description);
	State->Make		   = HString(Tracker->Heap, State->Make);
	State->Model	   = HString(Tracker->Heap, State->Model);
	ReleaseWlOutputState(Tracker);
	if (Tracker->OnUpdate) Tracker->OnUpdate(This, Tracker, Tracker->UserData);
}

static void
HandleWlOutputScale(wl_output * nonnull This, wl_int Scale)
{
	wl_output_tracker *Tracker = This->UserData;
	Tracker->Pending.Scale	   = Scale;
}

static void
HandleWlOutputName(wl_output * nonnull This, wl_string Name)
{
	wl_output_tracker *Tracker = This->UserData;
	Heap_FreeA(Tracker->Pending.Name.Text);
	Tracker->Pending.Name = HString(Tracker->Heap, Name);
}

static void
HandleWlOutputDescription(wl_output * nonnull This, wl_string Description)
{
	wl_output_tracker *Tracker = This->UserData;
	Heap_FreeA(Tracker->Pending.Description.Text);
	Tracker->Pending.Description = HString(Tracker->Heap, Description);
}

wl_output_tracker * nullable
TrackWlOutput(
	wl_output * nonnull					WlOutput,
	nullable wl_output_tracker_OnUpdate OnUpdate,
	void * nullable						UserData
)
{
	heap *Heap = WlOutput->Display->GetHeap(WlOutput->Display);

	wl_output_tracker *Tracker;
	Tracker = Heap_AllocateA(Heap, sizeof(*Tracker));
	if (!Tracker) return nullptr;
	*Tracker = (typeof(*Tracker)){
		.Wl		  = WlOutput,
		.Heap	  = Heap,
		.OnUpdate = OnUpdate,
		.UserData = UserData,
		.State	  = {.Scale = 1},
		.Pending  = {.Scale = 1}
	};
	Platform_CreateMutex(&Tracker->Lock);

	Tracker->Wl->UserData		 = Tracker;
	Tracker->Wl->On->Geometry	 = HandleWlOutputGeometry;
	Tracker->Wl->On->Mode		 = HandleWlOutputMode;
	Tracker->Wl->On->Done		 = HandleWlOutputDone;
	Tracker->Wl->On->Scale		 = HandleWlOutputScale;
	Tracker->Wl->On->Name		 = HandleWlOutputName;
	Tracker->Wl->On->Description = HandleWlOutputDescription;
	return Tracker;
}

void
DestroyWlOutputTracker(wl_output_tracker * nullable Tracker)
{
	if (!Tracker) return;
	Tracker->Wl->Destroy(Tracker->Wl);
	Heap_FreeA(Tracker->State.Name.Text);
	Heap_FreeA(Tracker->State.Description.Text);
	Heap_FreeA(Tracker->State.Make.Text);
	Heap_FreeA(Tracker->State.Model.Text);
	Heap_FreeA(Tracker->Pending.Name.Text);
	Heap_FreeA(Tracker->Pending.Description.Text);
	Heap_FreeA(Tracker->Pending.Make.Text);
	Heap_FreeA(Tracker->Pending.Model.Text);
	Platform_DestroyMutex(&Tracker->Lock);
	Heap_FreeA(Tracker);
}

const wl_output_state * nonnull
AcquireWlOutputState(wl_output_tracker * nonnull Tracker)
{
	Platform_LockMutex(&Tracker->Lock);
	return &Tracker->State;
}

void
ReleaseWlOutputState(wl_output_tracker * nonnull Tracker)
{ Platform_UnlockMutex(&Tracker->Lock); }
