/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "output.h"

#include "../wayland.h"

#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>
#include <util/vector.h>
#include <wayland/protocol/core.h>
#include <wayland/wire.h>

static void
HandleOutputName(wl_output * nonnull This, wl_string Name)
{
	display_state  *State		  = This->Display->UserData;
	wayland_output *WaylandOutput = This->UserData;
	Heap_FreeA(WaylandOutput->Pending.Name.Text);
	WaylandOutput->Pending.Name = HString(State->Heap, Name);
}

static void
HandleOutputDescription(wl_output * nonnull This, wl_string Description)
{
	display_state  *State		  = This->Display->UserData;
	wayland_output *WaylandOutput = This->UserData;
	Heap_FreeA(WaylandOutput->Pending.Description.Text);
	WaylandOutput->Pending.Description = HString(State->Heap, Description);
}

static void
HandleOutputScale(wl_output * nonnull This, wl_int Scale)
{
	wayland_output *WaylandOutput = This->UserData;
	WaylandOutput->Pending.Scale  = Scale;
}

static void
HandleOutputMode(
	wl_output * nonnull This,
	wl_output_mode		Flags,
	wl_int				Width,
	wl_int				Height,
	wl_int				Refresh
)
{
	wayland_output *WaylandOutput = This->UserData;
	if (This->Version >= 2) {
		WaylandOutput->Pending.Mode			= Flags;
		WaylandOutput->Pending.HardwareSize = V2s32(Width, Height);
		WaylandOutput->Pending.RefreshRate	= Refresh;
	} else {
		AcquireOutputState(This);
		WaylandOutput->State.Mode		  = Flags;
		WaylandOutput->State.HardwareSize = V2s32(Width, Height);
		WaylandOutput->State.RefreshRate  = Refresh;
		ReleaseOutputState(This);
	}
}

static void
HandleOutputGeometry(
	wl_output * nonnull This,
	wl_int				X,
	wl_int				Y,
	wl_int				PhysicalWidth,
	wl_int				PhysicalHeight,
	wl_int				Refresh
)
{
	wayland_output *WaylandOutput = This->UserData;
	if (This->Version >= 2) {
		WaylandOutput->Pending.HardwareSize = V2s32(Width, Height);
		WaylandOutput->Pending.RefreshRate	= Refresh;
	} else {
		AcquireOutputState(This);
		WaylandOutput->State.HardwareSize = V2s32(Width, Height);
		WaylandOutput->State.RefreshRate  = Refresh;
		ReleaseOutputState(This);
	}
}

static void
HandleOutputDone(wl_output * nonnull This)
{
	display_state  *State		  = This->Display->UserData;
	wayland_output *WaylandOutput = This->UserData;
	output_state   *OutputState	  = AcquireOutputState(This);
	Heap_FreeA(OutputState->Name.Text);
	Heap_FreeA(OutputState->Description.Text);
	Heap_FreeA(OutputState->Make.Text);
	Heap_FreeA(OutputState->Model.Text);
	*OutputState			 = WaylandOutput->Pending;
	OutputState->Name		 = HString(State->Heap, OutputState->Name);
	OutputState->Description = HString(State->Heap, OutputState->Description);
	OutputState->Make		 = HString(State->Heap, OutputState->Make);
	OutputState->Model		 = HString(State->Heap, OutputState->Model);
	ReleaseOutputState(This);
}

wayland_output * nonnull
WaylandOutput(wl_output * nonnull Output)
{
	display_state  *State = Output->Display->UserData;
	wayland_output *WaylandOutput =
		Heap_AllocateA(State->Heap, sizeof(wayland_output));
	*WaylandOutput			= (wayland_output){};
	Output->UserData		= WaylandOutput;
	Output->On->Name		= HandleOutputName;
	Output->On->Description = HandleOutputDescription;
	Output->On->Scale		= HandleOutputScale;
	Output->On->Mode		= HandleOutputMode;
	Output->On->Geometry	= HandleOutputGeometry;
	Output->On->Done		= HandleOutputDone;
}

void
DestroyWaylandOutput(wl_output * nonnull Output)
{
	wayland_output *WaylandOutput = Output->UserData;
	Heap_FreeA(WaylandOutput->State.Name.Text);
	Heap_FreeA(WaylandOutput->State.Description.Text);
	Heap_FreeA(WaylandOutput->State.Make.Text);
	Heap_FreeA(WaylandOutput->State.Model.Text);
	Heap_FreeA(WaylandOutput->Pending.Name.Text);
	Heap_FreeA(WaylandOutput->Pending.Description.Text);
	Heap_FreeA(WaylandOutput->Pending.Make.Text);
	Heap_FreeA(WaylandOutput->Pending.Model.Text);
	Heap_FreeA(WaylandOutput);
	if (Output->Version >= 3) Output->Do->Release(Output);
	else Output->Free(Output);
}

const output_state * nonnull
AcquireOutputState(wl_output * nonnull This)
{
	wayland_output *WaylandOutput = This->UserData;
	Platform_LockMutex(&WaylandOutput->StateLock);
	return &WaylandOutput->State;
}

void
ReleaseOutputState(wl_output * nonnull This)
{
	wayland_output *WaylandOutput = This->UserData;
	Platform_UnlockMutex(&WaylandOutput->StateLock);
}
