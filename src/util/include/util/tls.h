/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "memory.h"
#include "set.h"

#include <platform/shared.h>
#include <shared.h>

typedef struct tls {
	hashmap ThreadMap;
} tls;

exported tls  Tls_Init(heap *Heap, usize EntrySize);
exported vptr Tls_Get(tls *Tls, thread_handle *Thread);
exported b08  Tls_Set(tls *Tls, vptr Entry, thread_handle *Thread);
exported b08  Tls_Remove(tls *Tls, thread_handle *Thread);
