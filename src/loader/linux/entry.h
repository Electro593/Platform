/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "elf.h"
#include "linux.h"

#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <util/string.h>

typedef struct loader_state {
	usize PageSize;
	c08 **EnvParams;

	string AbsoluteProgramName;

	heap   *Heap;
	hashmap Links;

	sys_r_debug	  Debug;
	sys_link_map *DebugLastLink;
} loader_state;

typedef struct loader_module {
	elf_state	  Elf;
	sys_link_map *Link;
	usize		  RefCount;
} loader_module;
