/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>
#include <util/vector.h>
#include <wayland/core.h>
#include <wayland/protocol/core.h>
#include <wayland/wire.h>

static void
HandleOutputName(wl_output * nonnull This, wl_string Name)
{
	wayland_output *Output = This->UserData;
	Heap_FreeA(Output->Pending.Name.Text);
	Output->Pending.Name	= HString(Output->Heap, Name);
	wl_output_event_Name On = Output->Shim->On->Name;
	if (On) On(This, Name);
}

static void
HandleOutputDescription(wl_output * nonnull This, wl_string Description)
{
	wayland_output *Output = This->UserData;
	Heap_FreeA(Output->Pending.Description.Text);
	Output->Pending.Description	   = HString(Output->Heap, Description);
	wl_output_event_Description On = Output->Shim->On->Description;
	if (On) On(This, Description);
}

static void
HandleOutputScale(wl_output * nonnull This, wl_int Scale)
{
	wayland_output *Output	 = This->UserData;
	Output->Pending.Scale	 = Scale;
	wl_output_event_Scale On = Output->Shim->On->Scale;
	if (On) On(This, Scale);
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
	wayland_output *Output = This->UserData;
	output_state   *State  = &Output->Pending;
	if (This->Version < 2) {
		WlOutputAcquire(This);
		State = &Output->State;
	}
	State->Mode			= Flags;
	State->HardwareSize = V2s32(Width, Height);
	State->RefreshRate	= Refresh;
	if (This->Version < 2) WlOutputRelease(This);
	wl_output_event_Mode On = Output->Shim->On->Mode;
	if (On) On(This, Flags, Width, Height, Refresh);
}

static void
HandleOutputGeometry(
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
	wayland_output *Output = This->UserData;
	output_state   *State  = &Output->Pending;
	if (This->Version < 2) {
		WlOutputAcquire(This);
		State = &Output->State;
	}
	Heap_FreeA(Output->Pending.Make.Text);
	Heap_FreeA(Output->Pending.Model.Text);
	State->Make			= HString(Output->Heap, Make);
	State->Model		= HString(Output->Heap, Model);
	State->Position		= V2s32(X, Y);
	State->PhysicalSize = V2s32(PhysicalWidth, PhysicalHeight);
	State->Subpixel		= Subpixel;
	State->Transform	= Transform;
	if (This->Version < 2) WlOutputRelease(This);
	wl_output_event_Geometry On = Output->Shim->On->Geometry;
	if (On)
		On(This,
		   X,
		   Y,
		   PhysicalWidth,
		   PhysicalHeight,
		   Subpixel,
		   Make,
		   Model,
		   Transform);
}

static void
HandleOutputDone(wl_output * nonnull This)
{
	wayland_output *Output = This->UserData;
	WlOutputAcquire(This);
	output_state *State = &Output->State;
	Heap_FreeA(State->Name.Text);
	Heap_FreeA(State->Description.Text);
	Heap_FreeA(State->Make.Text);
	Heap_FreeA(State->Model.Text);
	*State			   = Output->Pending;
	State->Name		   = HString(Output->Heap, State->Name);
	State->Description = HString(Output->Heap, State->Description);
	State->Make		   = HString(Output->Heap, State->Make);
	State->Model	   = HString(Output->Heap, State->Model);
	WlOutputRelease(This);
	wl_output_event_Done On = Output->Shim->On->Done;
	if (On) On(This);
}

wl_output *
WlOutputInit(wl_output * nonnull WlOutput, heap * nonnull Heap)
{
	wl_output *Shim		  = WlOutput->CreateShim(WlOutput);
	Shim->UserData		  = WlOutput->UserData;
	Shim->On->Name		  = WlOutput->On->Name;
	Shim->On->Description = WlOutput->On->Description;
	Shim->On->Scale		  = WlOutput->On->Scale;
	Shim->On->Mode		  = WlOutput->On->Mode;
	Shim->On->Geometry	  = WlOutput->On->Geometry;
	Shim->On->Done		  = WlOutput->On->Done;

	wayland_output *Output	  = Heap_AllocateA(Heap, sizeof(wayland_output));
	*Output					  = (wayland_output){.Shim = Shim, .Heap = Heap};
	WlOutput->UserData		  = Output;
	WlOutput->On->Name		  = HandleOutputName;
	WlOutput->On->Description = HandleOutputDescription;
	WlOutput->On->Scale		  = HandleOutputScale;
	WlOutput->On->Mode		  = HandleOutputMode;
	WlOutput->On->Geometry	  = HandleOutputGeometry;
	WlOutput->On->Done		  = HandleOutputDone;

	return Shim;
}

void
WlOutputDestroy(wl_output * nonnull WlOutput)
{
	wl_output *Base = (void *) WlObjectBase((void *) WlOutput);
	if (WlOutput != Base) WlOutput->Free(WlOutput);

	wayland_output *Output = Base->UserData;
	Heap_FreeA(Output->State.Name.Text);
	Heap_FreeA(Output->State.Description.Text);
	Heap_FreeA(Output->State.Make.Text);
	Heap_FreeA(Output->State.Model.Text);
	Heap_FreeA(Output->Pending.Name.Text);
	Heap_FreeA(Output->Pending.Description.Text);
	Heap_FreeA(Output->Pending.Make.Text);
	Heap_FreeA(Output->Pending.Model.Text);
	Heap_FreeA(Output);

	if (Base->Version >= 3) Base->Do->Release(Base);
	else Base->Free(Base);
}

const output_state * nonnull
WlOutputAcquire(wl_output * nonnull WlOutput)
{
	wl_output	   *Base   = (void *) WlObjectBase((void *) WlOutput);
	wayland_output *Output = Base->UserData;
	Platform_LockMutex(&Output->StateLock);
	return &Output->State;
}

void
WlOutputRelease(wl_output * nonnull WlOutput)
{
	wl_output	   *Base   = (void *) WlObjectBase((void *) WlOutput);
	wayland_output *Output = Base->UserData;
	Platform_UnlockMutex(&Output->StateLock);
}
