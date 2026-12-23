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

typedef enum sys_r_debug_state {
	SYS_R_DEBUG_STATE_CONSISTENT,
	SYS_R_DEBUG_STATE_ADD,
	SYS_R_DEBUG_STATE_DELETE
} sys_r_debug_state;

typedef struct sys_link_map {
	usize				 DeltaAddr;
	c08					*FileName;
	vptr				 Dynamics;
	struct sys_link_map *Next;
	struct sys_link_map *Prev;
} sys_link_map;

typedef struct sys_r_debug {
	s32			  Version;
	sys_link_map *LinkMap;
	void (*Breakpoint)(void);
	sys_r_debug_state State;
	vptr			  LoaderBase;
} sys_r_debug;

#endif
