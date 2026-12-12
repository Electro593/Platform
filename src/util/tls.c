/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <platform/platform.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <util/tls.h>

tls
Tls_Init(heap *Heap, usize EntrySize)
{
	Assert(Heap);
	Assert(EntrySize > 0);

	tls Tls		  = {0};
	Tls.ThreadMap = HashMap_Init(Heap, sizeof(s32), EntrySize);
	return Tls;
}

vptr
Tls_Get(tls *Tls, thread_handle *Thread)
{
	Assert(Tls);
	Assert(Tls->ThreadMap.Data);

	s32	 ThreadId = Platform_GetThreadId(Thread);
	vptr Entry	  = HashMap_GetRef(&Tls->ThreadMap, &ThreadId);
	if (Entry) return Entry;

	return HashMap_Add(&Tls->ThreadMap, &ThreadId, NULL);
}

b08
Tls_Set(tls *Tls, vptr Entry, thread_handle *Thread)
{
	Assert(Tls);
	Assert(Tls->ThreadMap.Data);
	Assert(Entry);

	s32 ThreadId = Platform_GetThreadId(Thread);
	return HashMap_Add(&Tls->ThreadMap, &ThreadId, Entry) != NULL;
}

b08
Tls_Remove(tls *Tls, thread_handle *Thread)
{
	Assert(Tls);
	Assert(Tls->ThreadMap.Data);

	s32 ThreadId = Platform_GetThreadId(Thread);
	return HashMap_Remove(&Tls->ThreadMap, &ThreadId, NULL, NULL);
}
