/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <platform/shared.h>
#include <shared.h>
#include <util/string.h>
#include <util/vector.h>
#include <wayland/protocol/core.h>

typedef struct output_state {
	v2s32 Position;
	v2s32 PhysicalSize;
	v2s32 HardwareSize;
	s32	  RefreshRate;

	wl_output_mode		Mode;
	wl_output_subpixel	Subpixel;
	wl_output_transform Transform;
	s32					Scale;

	string Name;
	string Description;
	string Make;
	string Model;
} output_state;

typedef struct wayland_output {
	wl_output * nonnull Wl;

	mutex_handle StateLock;
	output_state State;
	output_state Pending;
} wayland_output;

wayland_output * nonnull WaylandOutput(wl_output * nonnull Output);
void					 DestroyWaylandOutput(wl_output						*nonnull Output);

const output_state * nonnull AcquireOutputState(wl_output * nonnull This);
void						 ReleaseOutputState(wl_output						  *nonnull This);
