/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <shared.h>

#if defined(X64)

typedef enum linux_r_debug_state {
	LINUX_R_DEBUG_STATE_CONSISTENT,
	LINUX_R_DEBUG_STATE_ADD,
	LINUX_R_DEBUG_STATE_DELETE
} linux_r_debug_state;

typedef struct linux_link_map {
	usize				   DeltaAddr;
	c08					  *FileName;
	vptr				   Dynamics;
	struct linux_link_map *Next;
	struct linux_link_map *Prev;
} linux_link_map;

typedef struct linux_r_debug {
	s32				Version;
	linux_link_map *LinkMap;
	void (*Breakpoint)(void);
	linux_r_debug_state State;
	vptr				LoaderBase;
} linux_r_debug;

#endif
