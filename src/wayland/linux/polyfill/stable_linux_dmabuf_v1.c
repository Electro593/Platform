/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "stable_linux_dmabuf_v1.h"

#include <linux.h>
#include <platform/linux/drm.h>
#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <wayland/polyfill/stable_linux_dmabuf_v1.h>
#include <wayland/protocol/core.h>
#include <wayland/protocol/stable_linux_dmabuf_v1.h>
#include <wayland/wire.h>

static void
HandleLegacyFormatsDone(wl_callback * nonnull This, unused wl_uint Data)
{
	zwp_linux_dmabuf_v1_tracker *Tracker = This->UserData;

	Tracker->LegacyCallback = nullptr;

	Tracker->LegacyFormatTableFd = LinuxMemFdCreate("", LINUX_MFD_CLOEXEC);
	if (Tracker->LegacyFormatTableFd < 0) return;

	Tracker->LegacyFormatTableSize =
		Tracker->LegacyFormatMap.EntryCount * Tracker->LegacyFormatMap.KeySize;

	s32 Result = LinuxFTruncate(
		Tracker->LegacyFormatTableFd,
		Tracker->LegacyFormatTableSize
	);
	if (Result < 0) return;

	Tracker->LegacyFormatTable = LinuxMMap(
		nullptr,
		Tracker->LegacyFormatTableSize,
		LINUX_PROT_READ | LINUX_PROT_WRITE,
		LINUX_MAP_SHARED,
		Tracker->LegacyFormatTableFd,
		0
	);
	if ((usize) Tracker->LegacyFormatTable >= (usize) -LINUX_MAX_ERRNO) {
		Tracker->LegacyFormatTable = nullptr;
		return;
	}

	usize I = 0;
	HASHMAP_FOREACH_KEY (
		&Tracker->LegacyFormatMap,
		typeof(*Tracker->LegacyFormatTable)
	)
		Tracker->LegacyFormatTable[I++] = It;

	LinuxMProtect(
		Tracker->LegacyFormatTable,
		Tracker->LegacyFormatTableSize,
		LINUX_PROT_READ
	);

	HashMap_Free(&Tracker->LegacyFormatMap);
}

static void
HandleLegacyFeedbackDone(wl_callback * nonnull This, unused wl_uint Data)
{
	zwp_linux_dmabuf_v1_feedback_tracker *Tracker = This->UserData;
	zwp_linux_dmabuf_v1_tracker			 *Dmabuf  = Tracker->Dmabuf->UserData;

	Tracker->LegacyCallback = nullptr;

	AcquireZwpLinuxDmabufFeedbackV1State(Tracker);
	zwp_linux_dmabuf_v1_feedback_state *State = &Tracker->State;

	State->FormatTable = LinuxMMap(
		nullptr,
		Dmabuf->LegacyFormatTableSize,
		LINUX_PROT_READ,
		LINUX_MAP_SHARED,
		Dmabuf->LegacyFormatTableFd,
		0
	);
	if ((usize) State->FormatTable >= (usize) -LINUX_MAX_ERRNO)
		State->FormatTable = nullptr;

	State->FormatTableSize = Dmabuf->LegacyFormatTableSize;
	usize FormatCount =
		State->FormatTableSize / sizeof(typeof(*State->FormatTable));

	State->Tranches = ArrayList_Init(
		Dmabuf->Heap,
		sizeof(typeof(Tracker->PendingTranche)),
		4
	);

	drm_node		  *Node;
	drm_node_iterator *Iter = IterateDrmNodes(Dmabuf->Heap, nullptr);
	while ((Node = NextDrmNode(Iter))) {
		if (DrmNodeType(Node) != LINUX_DRM_TYPE_RENDER) {
			FreeDrmNode(Node);
			continue;
		}

		typeof(Tracker->PendingTranche) Tranche = {
			.Device = Node,
			.FormatTableIndices =
				ArrayList_Init(Dmabuf->Heap, sizeof(u16), FormatCount),
			.Flags = ZWP_LINUX_DMABUF_FEEDBACK_V1_TRANCHE_FLAGS_SAMPLING
		};

		for (u16 I = 0; I < FormatCount; I++)
			ArrayList_Push(&Tranche.FormatTableIndices, &I);

		ArrayList_Push(&State->Tranches, &Tranche);
	}
	FreeDrmNodeIterator(Iter);

	ReleaseZwpLinuxDmabufFeedbackV1State(Tracker);

	if (Tracker->OnUpdate)
		Tracker->OnUpdate(Dmabuf->Wl, Tracker, Tracker->UserData);
}

static void
HandleZwpLinuxDmabufV1Format(
	zwp_linux_dmabuf_v1 * nonnull This,
	linux_drm_format			  Format
)
{
	zwp_linux_dmabuf_v1_tracker		   *Tracker = This->UserData;
	typeof(*Tracker->LegacyFormatTable) Entry	= {
		.Format	  = Format,
		.Modifier = DRM_FORMAT_MOD_INVALID
	};
	HashMap_Set(&Tracker->LegacyFormatMap, &Entry, nullptr, nullptr, nullptr);
}

static void
HandleZwpLinuxDmabufV1Modifier(
	zwp_linux_dmabuf_v1 * nonnull This,
	linux_drm_format			  Format,
	wl_uint						  ModifierHigh,
	wl_uint						  ModifierLow
)
{
	zwp_linux_dmabuf_v1_tracker		   *Tracker = This->UserData;
	typeof(*Tracker->LegacyFormatTable) Entry	= {
		.Format	  = Format,
		.Modifier = (u64) ModifierHigh << 32 | ModifierLow
	};
	HashMap_Set(&Tracker->LegacyFormatMap, &Entry, nullptr, nullptr, nullptr);
}

zwp_linux_dmabuf_v1_tracker * nullable
TrackZwpLinuxDmabufV1(zwp_linux_dmabuf_v1 * nonnull ZwpLinuxDmabufV1)
{
	wl_display *Display = ZwpLinuxDmabufV1->Display;
	heap	   *Heap	= Display->GetHeap(Display);

	zwp_linux_dmabuf_v1_tracker *Tracker;
	Tracker = Heap_AllocateA(Heap, sizeof(*Tracker));
	if (!Tracker) return nullptr;
	*Tracker = (typeof(*Tracker)){
		.Wl					 = ZwpLinuxDmabufV1,
		.Heap				 = Heap,
		.LegacyFormatTableFd = -1
	};

	Tracker->Wl->UserData	  = Tracker;
	Tracker->Wl->On->Format	  = HandleZwpLinuxDmabufV1Format;
	Tracker->Wl->On->Modifier = HandleZwpLinuxDmabufV1Modifier;

	if (Tracker->Wl->Version < 4) {
		Tracker->LegacyFormatMap =
			HashMap_Init(Heap, sizeof(typeof(*Tracker->LegacyFormatTable)), 0);

		wl_display *Shim = Display->CreateShim(Display);
		Shim->LinkQueue(Shim, Tracker->Wl->Queue);
		Tracker->LegacyCallback			  = Shim->Do->Sync(Shim);
		Tracker->LegacyCallback->UserData = Tracker;
		Tracker->LegacyCallback->On->Done = HandleLegacyFormatsDone;
		Shim->Free(Shim);
	}

	return Tracker;
}

void
DestroyZwpLinuxDmabufV1Tracker(zwp_linux_dmabuf_v1_tracker * nonnull Tracker)
{
	if (!Tracker) return;
	Tracker->Wl->Do->Destroy(Tracker->Wl);
	if (Tracker->LegacyCallback)
		Tracker->LegacyCallback->Free(Tracker->LegacyCallback);

	HashMap_Free(&Tracker->LegacyFormatMap);
	if (Tracker->LegacyFormatTable)
		LinuxMUnmap(Tracker->LegacyFormatTable, Tracker->LegacyFormatTableSize);
	if (Tracker->LegacyFormatTableFd >= 0)
		LinuxClose(Tracker->LegacyFormatTableFd);

	Heap_FreeA(Tracker);
}

static void
HandleZwpLinuxDmabufFeedbackV1Done(zwp_linux_dmabuf_feedback_v1 * nonnull This)
{
	zwp_linux_dmabuf_v1_feedback_tracker *Tracker = This->UserData;

	if (Tracker->MainDevice) {
		ARRAY_LIST_FOREACH_PTR (
			&Tracker->Pending.Tranches,
			typeof(Tracker->PendingTranche)
		)
		{
			if (!DrmDevicesAreEqual(Tracker->MainDevice, It->Device)) continue;
			It->Flags |= ZWP_LINUX_DMABUF_FEEDBACK_V1_TRANCHE_FLAGS_SAMPLING;
		}
		FreeDrmNode(Tracker->MainDevice);
		Tracker->MainDevice = nullptr;
	}

	AcquireZwpLinuxDmabufFeedbackV1State(Tracker);

	ARRAY_LIST_FOREACH (
		&Tracker->State.Tranches,
		typeof(Tracker->PendingTranche)
	)
	{
		FreeDrmNode(It.Device);
		ArrayList_Free(&It.FormatTableIndices);
	}
	ArrayList_Free(&Tracker->State.Tranches);
	Tracker->State.Tranches = Tracker->Pending.Tranches;

	if (Tracker->Pending.FormatTableSize) {
		if (Tracker->State.FormatTable)
			LinuxMUnmap(
				Tracker->State.FormatTable,
				Tracker->State.FormatTableSize
			);
		Tracker->State.FormatTable	   = Tracker->Pending.FormatTable;
		Tracker->State.FormatTableSize = Tracker->Pending.FormatTableSize;
	}

	ReleaseZwpLinuxDmabufFeedbackV1State(Tracker);
	Tracker->Pending = (typeof(Tracker->Pending)){};

	if (Tracker->OnUpdate)
		Tracker->OnUpdate(Tracker->Dmabuf, Tracker, Tracker->UserData);
}

static void
HandleZwpLinuxDmabufFeedbackV1FormatTable(
	zwp_linux_dmabuf_feedback_v1 * nonnull This,
	wl_file								   Fd,
	wl_uint								   Size
)
{
	zwp_linux_dmabuf_v1_feedback_tracker *Tracker = This->UserData;

	if (Tracker->Pending.FormatTable)
		LinuxMUnmap(
			Tracker->Pending.FormatTable,
			Tracker->Pending.FormatTableSize
		);

	Tracker->Pending.FormatTableSize = Size;
	Tracker->Pending.FormatTable =
		LinuxMMap(nullptr, Size, LINUX_PROT_READ, LINUX_MAP_PRIVATE, Fd, 0);

	if ((usize) Tracker->Pending.FormatTable >= (usize) -LINUX_MAX_ERRNO)
		Tracker->Pending.FormatTable = nullptr;

	LinuxClose(Fd);
}

static void
HandleZwpLinuxDmabufFeedbackV1MainDevice(
	zwp_linux_dmabuf_feedback_v1 * nonnull This,
	wl_array							   Device
)
{
	zwp_linux_dmabuf_v1_feedback_tracker *Tracker = This->UserData;
	zwp_linux_dmabuf_v1_tracker			 *Dmabuf  = Tracker->Dmabuf->UserData;

	linux_dev Dev = 0;
	Mem_Cpy(&Dev, Device.Data, MIN(Device.Size, sizeof(linux_dev)));

	FreeDrmNode(Tracker->MainDevice);
	Tracker->MainDevice = OpenDrmRenderNodeFromDevice(Dmabuf->Heap, Dev);
}

static void
HandleZwpLinuxDmabufFeedbackV1TrancheDone(
	zwp_linux_dmabuf_feedback_v1 * nonnull This
)
{
	zwp_linux_dmabuf_v1_feedback_tracker *Tracker = This->UserData;
	zwp_linux_dmabuf_v1_tracker			 *Dmabuf  = Tracker->Dmabuf->UserData;

	if (!Tracker->Pending.Tranches.Data)
		Tracker->Pending.Tranches = ArrayList_Init(
			Dmabuf->Heap,
			sizeof(typeof(Tracker->PendingTranche)),
			8
		);

	ArrayList_Push(&Tracker->Pending.Tranches, &Tracker->PendingTranche);
	Tracker->PendingTranche = (typeof(Tracker->PendingTranche)){};
}

static void
HandleZwpLinuxDmabufFeedbackV1TrancheTargetDevice(
	zwp_linux_dmabuf_feedback_v1 * nonnull This,
	wl_array							   Device
)
{
	zwp_linux_dmabuf_v1_feedback_tracker *Tracker = This->UserData;
	zwp_linux_dmabuf_v1_tracker			 *Dmabuf  = Tracker->Dmabuf->UserData;

	linux_dev Dev = 0;
	Mem_Cpy(&Dev, Device.Data, MIN(Device.Size, sizeof(linux_dev)));

	FreeDrmNode(Tracker->PendingTranche.Device);
	Tracker->PendingTranche.Device =
		OpenDrmRenderNodeFromDevice(Dmabuf->Heap, Dev);
}

static void
HandleZwpLinuxDmabufFeedbackV1TrancheFormats(
	zwp_linux_dmabuf_feedback_v1 * nonnull This,
	wl_array							   Indices
)
{
	zwp_linux_dmabuf_v1_feedback_tracker *Tracker = This->UserData;
	zwp_linux_dmabuf_v1_tracker			 *Dmabuf  = Tracker->Dmabuf->UserData;

	usize IndexCount = Indices.Size / sizeof(u16);
	u16	 *Values	 = (u16 *) Indices.Data;

	if (!Tracker->PendingTranche.FormatTableIndices.Data)
		Tracker->PendingTranche.FormatTableIndices =
			ArrayList_Init(Dmabuf->Heap, sizeof(u16), IndexCount);

	for (usize I = 0; I < IndexCount; I++)
		ArrayList_Push(&Tracker->PendingTranche.FormatTableIndices, &Values[I]);
}

static void
HandleZwpLinuxDmabufFeedbackV1TrancheFlags(
	zwp_linux_dmabuf_feedback_v1 * nonnull	   This,
	zwp_linux_dmabuf_feedback_v1_tranche_flags Flags
)
{
	zwp_linux_dmabuf_v1_feedback_tracker *Tracker  = This->UserData;
	Tracker->PendingTranche.Flags				  |= Flags;
}

zwp_linux_dmabuf_v1_feedback_tracker * nullable
TrackZwpLinuxDmabufFeedbackV1(
	zwp_linux_dmabuf_v1_tracker * nonnull ZwpLinuxDmabufV1Tracker,
	wl_surface * nullable				  WlSurface,
	nullable zwp_linux_dmabuf_v1_feedback_tracker_OnUpdate OnUpdate,
	void * nullable										   UserData
)
{
	heap				*Heap	 = ZwpLinuxDmabufV1Tracker->Heap;
	zwp_linux_dmabuf_v1 *Dmabuf	 = ZwpLinuxDmabufV1Tracker->Wl;
	wl_display			*Display = Dmabuf->Display;

	zwp_linux_dmabuf_v1_feedback_tracker *Tracker;
	Tracker = Heap_AllocateA(Heap, sizeof(*Tracker));
	if (!Tracker) return nullptr;
	*Tracker = (typeof(*Tracker)){
		.Dmabuf	  = Dmabuf,
		.OnUpdate = OnUpdate,
		.UserData = UserData
	};
	Platform_CreateMutex(&Tracker->Lock);

	wl_queue *Queue = Display->CreateQueue(Display);

	if (Dmabuf->Version < 4) {
		wl_display *Shim = Display->CreateShim(Display);
		Shim->LinkQueue(Shim, Queue);
		Tracker->LegacyCallback = Shim->Do->Sync(Shim);
		Shim->Free(Shim);
		Tracker->LegacyCallback->UserData = Tracker;
		Tracker->LegacyCallback->On->Done = HandleLegacyFeedbackDone;
	} else {
		zwp_linux_dmabuf_v1 *Shim = Dmabuf->CreateShim(Dmabuf);
		Shim->LinkQueue(Shim, Queue);
		Tracker->Wl = WlSurface ? Shim->Do->GetSurfaceFeedback(Shim, WlSurface)
								: Shim->Do->GetDefaultFeedback(Shim);
		Shim->Free(Shim);

		Tracker->Wl->UserData = Tracker;
		Tracker->Wl->On->Done = HandleZwpLinuxDmabufFeedbackV1Done;
		Tracker->Wl->On->FormatTable =
			HandleZwpLinuxDmabufFeedbackV1FormatTable;
		Tracker->Wl->On->MainDevice = HandleZwpLinuxDmabufFeedbackV1MainDevice;
		Tracker->Wl->On->TrancheDone =
			HandleZwpLinuxDmabufFeedbackV1TrancheDone;
		Tracker->Wl->On->TrancheTargetDevice =
			HandleZwpLinuxDmabufFeedbackV1TrancheTargetDevice;
		Tracker->Wl->On->TrancheFormats =
			HandleZwpLinuxDmabufFeedbackV1TrancheFormats;
		Tracker->Wl->On->TrancheFlags =
			HandleZwpLinuxDmabufFeedbackV1TrancheFlags;
	}

	Queue->Merge(Queue, WlSurface ? WlSurface->Queue : Dmabuf->Queue);
	return Tracker;
}

void
DestroyZwpLinuxDmabufFeedbackV1Tracker(
	zwp_linux_dmabuf_v1_feedback_tracker * nullable Tracker
)
{
	if (!Tracker) return;
	if (Tracker->Wl) Tracker->Wl->Do->Destroy(Tracker->Wl);
	if (Tracker->LegacyCallback)
		Tracker->LegacyCallback->Free(Tracker->LegacyCallback);

	FreeDrmNode(Tracker->MainDevice);
	FreeDrmNode(Tracker->PendingTranche.Device);
	ArrayList_Free(&Tracker->PendingTranche.FormatTableIndices);

	ARRAY_LIST_FOREACH (&Tracker->Pending.Tranches, zwp_linux_dmabuf_v1_tranche)
	{
		FreeDrmNode(It.Device);
		ArrayList_Free(&It.FormatTableIndices);
	}
	ArrayList_Free(&Tracker->Pending.Tranches);
	if (Tracker->Pending.FormatTable)
		LinuxMUnmap(
			Tracker->Pending.FormatTable,
			Tracker->Pending.FormatTableSize
		);

	ARRAY_LIST_FOREACH (&Tracker->State.Tranches, zwp_linux_dmabuf_v1_tranche) {
		FreeDrmNode(It.Device);
		ArrayList_Free(&It.FormatTableIndices);
	}
	ArrayList_Free(&Tracker->State.Tranches);
	if (Tracker->State.FormatTable)
		LinuxMUnmap(Tracker->State.FormatTable, Tracker->State.FormatTableSize);

	Platform_DestroyMutex(&Tracker->Lock);
	Heap_FreeA(Tracker);
}

const zwp_linux_dmabuf_v1_feedback_state *
AcquireZwpLinuxDmabufFeedbackV1State(
	zwp_linux_dmabuf_v1_feedback_tracker * nonnull Tracker
)
{
	Platform_LockMutex(&Tracker->Lock);
	return &Tracker->State;
}

void
ReleaseZwpLinuxDmabufFeedbackV1State(
	zwp_linux_dmabuf_v1_feedback_tracker * nonnull Tracker
)
{ Platform_UnlockMutex(&Tracker->Lock); }

zwp_linux_buffer_params_v1 * nullable
CreateZwpLinuxDmabufV1BufferParams(
	zwp_linux_dmabuf_v1_tracker * nonnull Tracker
)
{ return Tracker->Wl->Do->CreateParams(Tracker->Wl); }

static void
HandleZwpLinuxBufferParamsV1Created(
	zwp_linux_buffer_params_v1 * nonnull This,
	wl_buffer * nonnull					 WlBuffer
)
{
	wl_buffer **BufferOut = This->UserData;
	*BufferOut			  = WlBuffer;
}

static void
HandleZwpLinuxBufferParamsV1Failed(zwp_linux_buffer_params_v1 * nonnull This)
{
	wl_buffer **BufferOut = This->UserData;
	*BufferOut			  = nullptr;
}

wl_buffer * nullable
CreateZwpLinuxDmabufV1Buffer(
	zwp_linux_buffer_params_v1 * nonnull This,
	wl_int								 Width,
	wl_int								 Height,
	linux_drm_format					 Format,
	zwp_linux_buffer_params_v1_flags	 Flags
)
{
	if (This->Version >= 2)
		return This->Do->CreateImmed(This, Width, Height, Format, Flags);

	wl_queue  *OldQueue		= This->Queue;
	void	  *OldUserData	= This->UserData;
	auto	   OldOnCreated = This->On->Created;
	auto	   OldOnFailed	= This->On->Failed;
	wl_buffer *WlBuffer		= (void *) -1;

	wl_queue *Queue = This->Display->CreateQueue(This->Display);
	This->LinkQueue(This, Queue);
	This->UserData	  = &WlBuffer;
	This->On->Created = HandleZwpLinuxBufferParamsV1Created;
	This->On->Failed  = HandleZwpLinuxBufferParamsV1Failed;
	This->Do->Create(This, Width, Height, Format, Flags);
	This->Display->Flush(This->Display, -1);

	while (WlBuffer == (void *) -1 && Queue->Next(Queue, -1));
	if (WlBuffer == (void *) -1) WlBuffer = nullptr;
	if (WlBuffer) WlBuffer->LinkQueue(WlBuffer, OldQueue);
	This->LinkQueue(This, OldQueue);
	Queue->Free(Queue);

	This->UserData	  = OldUserData;
	This->On->Created = OldOnCreated;
	This->On->Failed  = OldOnFailed;
	return WlBuffer;
}
