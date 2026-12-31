/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <os.h>
#include <shared.h>
#include <util/alloc.h>
#include <util/alloc/bump.h>
#include <util/context.h>
#include <util/memory.h>
#include <util/os/mem.h>
#include <util/thread.h>

static s32
ThreadEntry(void * nullable Data)
{
	thread * nullable Thread = Data;
	if (!Thread) return 0;
	PushContext(&Thread->Context);
	auto Result = Thread->Callback(Thread->UserData);
	PopContext(&Thread->Context);
	return Result;
}

thread * nullable
CreateThread(
	heap *Heap,
	s32 (* nonnull Callback)(void * nullable UserData),
	void * nullable UserData
)
{
	thread * nullable Thread = Heap_AllocateA(Heap, sizeof(*Thread));

	auto Ctx  = GetContext();
	auto Temp = Ctx->TempAllocator;
	if (!AllocCaps(Temp).Multithreaded)
		Temp = CreateBumpAllocator(GetOsAllocator(), 0, 0);

	*Thread =
		(thread){.Context = *Ctx, .Callback = Callback, .UserData = UserData};

	Thread->Context.TempAllocator = Temp;
	if (!AllocCaps(Thread->Context.Allocator).Multithreaded)
		Thread->Context.Allocator = Temp;

	auto Handle = CreateOsThread(ThreadEntry, Thread);
	if (!Handle) {
		Heap_FreeA(Thread);
		return nullptr;
	}

	Thread->Handle = (void *) Handle;
	return Thread;
}

s32
JoinThread(thread * nullable Thread)
{
	if (!Thread) return 0;
	auto Result = JoinOsThread(Thread->Handle);
	if (!AllocCaps(Thread->Context.TempAllocator).Multithreaded)
		AllocDestroy(Thread->Context.TempAllocator);
	Heap_FreeA(Thread);
	return Result;
}
