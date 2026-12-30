/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <os.h>
#include <os/linux.h>
#include <shared.h>
#include <util/intrin.h>

os_state G_Os;

void * nullable
OsAlloc(usize Size)
{
	return LinuxMMap(
		nullptr,
		Size,
		LINUX_PROT_READ | LINUX_PROT_WRITE,
		LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS,
		-1,
		0
	);
}

void
OsFree(void * nonnull Base, usize Size)
{ LinuxMUnmap(Base, Size); }

pure usize
GetPageSize()
{ return G_Os.PageSize; }

bool
CreateOsMutex(os_mutex_handle * nonnull MutexOut)
{
	*MutexOut = (os_mutex_handle){};
	return true;
}

void
LockOsMutex(os_mutex_handle * nonnull Mutex)
{
	atomic u32 *Value = &Mutex->Value;

	u32 OldValue = 0;
	if (AtomicCompareExchange(Value, &OldValue, 1)) return;

	while (1) {
		OldValue = 0;
		if (AtomicCompareExchange(Value, &OldValue, 2)) return;
		OldValue = 1;
		if (AtomicCompareExchange(Value, &OldValue, 2))
			LinuxFutex(Value, LINUX_FUTEX_WAIT, 2, nullptr, nullptr, 0);
	}
}

void
UnlockOsMutex(os_mutex_handle * nonnull Mutex)
{
	atomic u32 *Value = &Mutex->Value;
	if (AtomicExchange(Value, 0) == 2)
		LinuxFutex(Value, LINUX_FUTEX_WAKE, 1, NULL, NULL, 0);
}

void
DestroyOsMutex(unused os_mutex_handle * nonnull Mutex)
{ Mutex->Value = 0; }

os_thread_handle * nullable
CreateOsThread(s32 (*Callback)(void * nullable Data), void * nullable Data)
{
	linux_pthread PThread;
	s32 Result = pthread_create(&PThread, nullptr, (void *) Callback, Data);
	return Result ? nullptr : (void *) PThread;
}

pure s32
GetOsThreadId()
{ return LinuxGetTid(); }

s32
JoinOsThread(os_thread_handle * nonnull Thread)
{
	void *Retval = nullptr;
	s32	  Result = pthread_join((usize) Thread, &Retval);
	Thread		 = nullptr;
	return Result ? Result : (s32) (usize) Retval;
}

void
ExitOsThread(s32 Code)
{ pthread_exit((void *) (usize) Code); }

void
OsInit()
{ }

void
OsExit(s32 Code)
{
	void (* const nonnull *Fini)() = G_Os.FiniArrayStart;
	while (Fini < G_Os.FiniArrayEnd) (*Fini++)();

	LinuxExitGroup(Code);
	while (1);
}
