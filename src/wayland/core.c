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
#include <wayland/core.h>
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
	wl_output_data	*Data  = This->UserData;
	wl_output_state *State = &Data->Pending;
	if (This->Version < 2) {
		WlOutputAcquireState(This);
		State = &Data->State;
	}
	Heap_FreeA(Data->Pending.Make.Text);
	Heap_FreeA(Data->Pending.Model.Text);
	State->Make			= HString(Data->Heap, Make);
	State->Model		= HString(Data->Heap, Model);
	State->Position		= V2s32(X, Y);
	State->PhysicalSize = V2s32(PhysicalWidth, PhysicalHeight);
	State->Subpixel		= Subpixel;
	State->Transform	= Transform;
	if (This->Version < 2) WlOutputReleaseState(This);

	auto On = Data->Shim->On->Geometry;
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
HandleWlOutputMode(
	wl_output * nonnull This,
	wl_output_mode		Flags,
	wl_int				Width,
	wl_int				Height,
	wl_int				Refresh
)
{
	wl_output_data	*Data  = This->UserData;
	wl_output_state *State = &Data->Pending;
	if (This->Version < 2) {
		WlOutputAcquireState(This);
		State = &Data->State;
	}
	State->Mode			= Flags;
	State->HardwareSize = V2s32(Width, Height);
	State->RefreshRate	= Refresh;
	if (This->Version < 2) WlOutputReleaseState(This);

	auto On = Data->Shim->On->Mode;
	if (On) On(This, Flags, Width, Height, Refresh);
}

static void
HandleWlOutputDone(wl_output * nonnull This)
{
	wl_output_data *Data = This->UserData;
	WlOutputAcquireState(This);
	wl_output_state *State = &Data->State;
	Heap_FreeA(State->Name.Text);
	Heap_FreeA(State->Description.Text);
	Heap_FreeA(State->Make.Text);
	Heap_FreeA(State->Model.Text);
	*State			   = Data->Pending;
	State->Name		   = HString(Data->Heap, State->Name);
	State->Description = HString(Data->Heap, State->Description);
	State->Make		   = HString(Data->Heap, State->Make);
	State->Model	   = HString(Data->Heap, State->Model);
	WlOutputReleaseState(This);

	auto On = Data->Shim->On->Done;
	if (On) On(This);
}

static void
HandleWlOutputScale(wl_output * nonnull This, wl_int Scale)
{
	wl_output_data *Data = This->UserData;
	Data->Pending.Scale	 = Scale;

	auto On = Data->Shim->On->Scale;
	if (On) On(This, Scale);
}

static void
HandleWlOutputName(wl_output * nonnull This, wl_string Name)
{
	wl_output_data *Data = This->UserData;
	Heap_FreeA(Data->Pending.Name.Text);
	Data->Pending.Name = HString(Data->Heap, Name);

	auto On = Data->Shim->On->Name;
	if (On) On(This, Name);
}

static void
HandleWlOutputDescription(wl_output * nonnull This, wl_string Description)
{
	wl_output_data *Data = This->UserData;
	Heap_FreeA(Data->Pending.Description.Text);
	Data->Pending.Description = HString(Data->Heap, Description);

	auto On = Data->Shim->On->Description;
	if (On) On(This, Description);
}

void
WlOutputInit(wl_output * nonnull * nonnull This, heap * nonnull Heap)
{
	wl_output *Base = *This;
	wl_output *Shim = *This = Base->CreateShim(Base);

	Shim->UserData		  = Base->UserData;
	Shim->On->Geometry	  = Base->On->Geometry;
	Shim->On->Mode		  = Base->On->Mode;
	Shim->On->Done		  = Base->On->Done;
	Shim->On->Scale		  = Base->On->Scale;
	Shim->On->Name		  = Base->On->Name;
	Shim->On->Description = Base->On->Description;

	wl_output_data *Data;
	Data  = Heap_AllocateA(Heap, sizeof(*Data));
	*Data = (typeof(*Data)){};

	Data->Heap = Heap;
	Data->Shim = Shim;
	Platform_CreateMutex(&Data->Lock);

	Base->UserData		  = Data;
	Base->On->Geometry	  = HandleWlOutputGeometry;
	Base->On->Mode		  = HandleWlOutputMode;
	Base->On->Done		  = HandleWlOutputDone;
	Base->On->Scale		  = HandleWlOutputScale;
	Base->On->Name		  = HandleWlOutputName;
	Base->On->Description = HandleWlOutputDescription;
}

void
WlOutputDestroy(wl_output * nonnull This)
{
	wl_output *Base = (void *) WlObjectBase((void *) This);
	if (This != Base) This->Free(This);
	if (Base->Version >= 3) Base->Do->Release(Base);
	else Base->Free(Base);

	wl_output_data *Data = Base->UserData;
	Heap_FreeA(Data->State.Name.Text);
	Heap_FreeA(Data->State.Description.Text);
	Heap_FreeA(Data->State.Make.Text);
	Heap_FreeA(Data->State.Model.Text);
	Heap_FreeA(Data->Pending.Name.Text);
	Heap_FreeA(Data->Pending.Description.Text);
	Heap_FreeA(Data->Pending.Make.Text);
	Heap_FreeA(Data->Pending.Model.Text);
	Platform_DestroyMutex(&Data->Lock);
	Heap_FreeA(Data);
}

const wl_output_state *
WlOutputAcquireState(wl_output * nonnull This)
{
	wl_output	   *Base = (void *) WlObjectBase((void *) This);
	wl_output_data *Data = Base->UserData;
	Platform_LockMutex(&Data->Lock);
	return &Data->State;
}

void
WlOutputReleaseState(wl_output * nonnull This)
{
	wl_output	   *Base = (void *) WlObjectBase((void *) This);
	wl_output_data *Data = Base->UserData;
	Platform_UnlockMutex(&Data->Lock);
}
