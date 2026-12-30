/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "memory.h"
#include "set.h"

#include <shared.h>

typedef struct tls {
	hashmap ThreadMap;
} tls;

api(util) tls Tls_Init(heap *Heap, usize EntrySize);
api(util) vptr Tls_Get(tls *Tls);
api(util) b08 Tls_Set(tls *Tls, vptr Entry);
api(util) b08 Tls_Remove(tls *Tls);
