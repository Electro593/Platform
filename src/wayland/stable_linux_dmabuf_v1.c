/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "stable_linux_dmabuf_v1.h"

#include <platform/linux.h>
#include <platform/linux/drm.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <wayland/protocol/stable_linux_dmabuf_v1.h>
#include <wayland/stable_linux_dmabuf_v1.h>
#include <wayland/wire.h>

static void
HandleZwpLinuxDmabufFeedbackV1Done(zwp_linux_dmabuf_feedback_v1 * nonnull This)
{
	zwp_linux_dmabuf_feedback_v1_data *Data = This->UserData;

	if (Data->MainDevice) {
		ARRAY_LIST_FOREACH_PTR (
			&Data->Pending.Tranches,
			typeof(Data->PendingTranche)
		)
		{
			if (!DrmDevicesAreEqual(Data->MainDevice, It->Device)) continue;
			It->Flags |= ZWP_LINUX_DMABUF_FEEDBACK_V1_TRANCHE_FLAGS_SAMPLING;
		}
		FreeDrmNode(Data->MainDevice);
		Data->MainDevice = nullptr;
	}

	ZwpLinuxDmabufFeedbackV1AcquireState(This);
	ARRAY_LIST_FOREACH (&Data->State.Tranches, typeof(Data->PendingTranche)) {
		FreeDrmNode(It.Device);
		ArrayList_Free(&It.FormatTableIndices);
	}
	ArrayList_Free(&Data->State.Tranches);
	Sys_MUnmap(Data->State.FormatTable, Data->State.FormatTableSize);
	Data->State = Data->Pending;
	ZwpLinuxDmabufFeedbackV1ReleaseState(This);

	Data->Pending = (typeof(Data->Pending)){};

	auto On = Data->Shim->On->Done;
	if (On) On(This);
}

static void
HandleZwpLinuxDmabufFeedbackV1FormatTable(
	zwp_linux_dmabuf_feedback_v1 * nonnull This,
	wl_file								   Fd,
	wl_uint								   Size
)
{
	zwp_linux_dmabuf_feedback_v1_data *Data = This->UserData;

	if (Data->Pending.FormatTable)
		Sys_MUnmap(Data->Pending.FormatTable, Data->Pending.FormatTableSize);

	Data->Pending.FormatTableSize = Size;
	Data->Pending.FormatTable =
		Sys_MMap(nullptr, Size, SYS_PROT_READ, SYS_MAP_PRIVATE, Fd, 0);

	if ((usize) Data->Pending.FormatTable >= (usize) -SYS_MAX_ERRNO)
		Data->Pending.FormatTable = nullptr;

	auto On = Data->Shim->On->FormatTable;
	if (On) On(This, Fd, Size);
	else Sys_Close(Fd);
}

static void
HandleZwpLinuxDmabufFeedbackV1MainDevice(
	zwp_linux_dmabuf_feedback_v1 * nonnull This,
	wl_array							   Device
)
{
	zwp_linux_dmabuf_feedback_v1_data *Data = This->UserData;

	sys_dev Dev = 0;
	Mem_Cpy(&Dev, Device.Data, MIN(Device.Size, sizeof(sys_dev)));

	FreeDrmNode(Data->MainDevice);
	Data->MainDevice = OpenDrmRenderNodeFromDevice(Data->Heap, Dev);

	auto On = Data->Shim->On->MainDevice;
	if (On) On(This, Device);
}

static void
HandleZwpLinuxDmabufFeedbackV1TrancheDone(
	zwp_linux_dmabuf_feedback_v1 * nonnull This
)
{
	zwp_linux_dmabuf_feedback_v1_data *Data = This->UserData;

	if (!Data->Pending.Tranches.Data)
		Data->Pending.Tranches =
			ArrayList_Init(Data->Heap, sizeof(typeof(Data->PendingTranche)), 8);

	ArrayList_Push(&Data->Pending.Tranches, &Data->PendingTranche);
	Data->PendingTranche = (typeof(Data->PendingTranche)){};

	auto On = Data->Shim->On->TrancheDone;
	if (On) On(This);
}

static void
HandleZwpLinuxDmabufFeedbackV1TrancheTargetDevice(
	zwp_linux_dmabuf_feedback_v1 * nonnull This,
	wl_array							   Device
)
{
	zwp_linux_dmabuf_feedback_v1_data *Data = This->UserData;

	sys_dev Dev = 0;
	Mem_Cpy(&Dev, Device.Data, MIN(Device.Size, sizeof(sys_dev)));

	FreeDrmNode(Data->PendingTranche.Device);
	Data->PendingTranche.Device = OpenDrmRenderNodeFromDevice(Data->Heap, Dev);

	auto On = Data->Shim->On->TrancheTargetDevice;
	if (On) On(This, Device);
}

static void
HandleZwpLinuxDmabufFeedbackV1TrancheFormats(
	zwp_linux_dmabuf_feedback_v1 * nonnull This,
	wl_array							   Indices
)
{
	zwp_linux_dmabuf_feedback_v1_data *Data = This->UserData;

	usize IndexCount = Indices.Size / sizeof(u16);
	u16	 *Values	 = (u16 *) Indices.Data;

	if (!Data->PendingTranche.FormatTableIndices.Data)
		Data->PendingTranche.FormatTableIndices =
			ArrayList_Init(Data->Heap, sizeof(u16), IndexCount);

	for (usize I = 0; I < IndexCount; I++)
		ArrayList_Push(&Data->PendingTranche.FormatTableIndices, &Values[I]);

	auto On = Data->Shim->On->TrancheFormats;
	if (On) On(This, Indices);
}

static void
HandleZwpLinuxDmabufFeedbackV1TrancheFlags(
	zwp_linux_dmabuf_feedback_v1 * nonnull	   This,
	zwp_linux_dmabuf_feedback_v1_tranche_flags Flags
)
{
	zwp_linux_dmabuf_feedback_v1_data *Data	 = This->UserData;
	Data->PendingTranche.Flags				|= Flags;

	auto On = Data->Shim->On->TrancheFlags;
	if (On) On(This, Flags);
}

void
ZwpLinuxDmabufFeedbackV1Init(
	zwp_linux_dmabuf_feedback_v1 * nonnull * nonnull This,
	heap * nonnull									 Heap
)
{
	zwp_linux_dmabuf_feedback_v1 *Base = *This;
	zwp_linux_dmabuf_feedback_v1 *Shim = *This = Base->CreateShim(Base);

	Shim->UserData				  = Base->UserData;
	Shim->On->Done				  = Base->On->Done;
	Shim->On->FormatTable		  = Base->On->FormatTable;
	Shim->On->MainDevice		  = Base->On->MainDevice;
	Shim->On->TrancheDone		  = Base->On->TrancheDone;
	Shim->On->TrancheTargetDevice = Base->On->TrancheTargetDevice;
	Shim->On->TrancheFormats	  = Base->On->TrancheFormats;
	Shim->On->TrancheFlags		  = Base->On->TrancheFlags;

	zwp_linux_dmabuf_feedback_v1_data *Data;
	Data  = Heap_AllocateA(Heap, sizeof(*Data));
	*Data = (typeof(*Data)){};

	Data->Heap = Heap;
	Data->Shim = Shim;
	Platform_CreateMutex(&Data->Lock);

	Base->UserData		  = Data;
	Base->On->Done		  = HandleZwpLinuxDmabufFeedbackV1Done;
	Base->On->FormatTable = HandleZwpLinuxDmabufFeedbackV1FormatTable;
	Base->On->MainDevice  = HandleZwpLinuxDmabufFeedbackV1MainDevice;
	Base->On->TrancheDone = HandleZwpLinuxDmabufFeedbackV1TrancheDone;
	Base->On->TrancheTargetDevice =
		HandleZwpLinuxDmabufFeedbackV1TrancheTargetDevice;
	Base->On->TrancheFormats = HandleZwpLinuxDmabufFeedbackV1TrancheFormats;
	Base->On->TrancheFlags	 = HandleZwpLinuxDmabufFeedbackV1TrancheFlags;
}

void
ZwpLinuxDmabufFeedbackV1Destroy(zwp_linux_dmabuf_feedback_v1 * nonnull This)
{
	zwp_linux_dmabuf_feedback_v1 *Base = (void *) WlObjectBase((void *) This);
	if (This != Base) This->Free(This);
	Base->Do->Destroy(Base);

	zwp_linux_dmabuf_feedback_v1_data *Data = Base->UserData;

	FreeDrmNode(Data->MainDevice);
	FreeDrmNode(Data->PendingTranche.Device);
	ArrayList_Free(&Data->PendingTranche.FormatTableIndices);

	ARRAY_LIST_FOREACH (
		&Data->Pending.Tranches,
		zwp_linux_dmabuf_feedback_v1_tranche
	)
	{
		FreeDrmNode(It.Device);
		ArrayList_Free(&It.FormatTableIndices);
	}
	ArrayList_Free(&Data->Pending.Tranches);
	Sys_MUnmap(Data->Pending.FormatTable, Data->Pending.FormatTableSize);

	ARRAY_LIST_FOREACH (
		&Data->State.Tranches,
		zwp_linux_dmabuf_feedback_v1_tranche
	)
	{
		FreeDrmNode(It.Device);
		ArrayList_Free(&It.FormatTableIndices);
	}
	ArrayList_Free(&Data->State.Tranches);
	Sys_MUnmap(Data->State.FormatTable, Data->State.FormatTableSize);

	Platform_DestroyMutex(&Data->Lock);
	Heap_FreeA(Data);
}

const zwp_linux_dmabuf_feedback_v1_state *
ZwpLinuxDmabufFeedbackV1State(zwp_linux_dmabuf_feedback_v1 * nonnull This)
{
	zwp_linux_dmabuf_feedback_v1 *Base = (void *) WlObjectBase((void *) This);
	zwp_linux_dmabuf_feedback_v1_data *Data = Base->UserData;
	Platform_LockMutex(&Data->Lock);
	return &Data->State;
}

void
ZwpLinuxDmabufFeedbackV1ReleaseState(
	zwp_linux_dmabuf_feedback_v1 * nonnull This
)
{
	zwp_linux_dmabuf_feedback_v1 *Base = (void *) WlObjectBase((void *) This);
	zwp_linux_dmabuf_feedback_v1_data *Data = Base->UserData;
	Platform_UnlockMutex(&Data->Lock);
}
