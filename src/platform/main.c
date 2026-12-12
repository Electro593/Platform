/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <platform/platform.h>
#include <shared.h>
#include <util/memory.h>
#include <util/set.h>
#include <util/string.h>
#include <util/vector.h>

struct platform_state {
	b08 CursorIsDisabled : 1;
	b08 WindowedApp		 : 1;
	b08 UtilIsLoaded	 : 1;
	b08 _Unused			 : 5;

	v2s32 RestoreCursorPos;
	v2s32 CursorPos;

	heap *Heap;

	hashmap ModuleTable;

	v2u32				   WindowSize;
	struct platform_funcs *Funcs;
	atomic execution_state ExecutionState;
	focus_state			   FocusState;
	platform_updates	   Updates;
	u08					   Buttons[5];
	u08					   Keys[256];

	r32 FPS;

	usize	ArgCount;
	string *Args;

	hashmap EnvTable;

#if defined(_LINUX)
	usize PageSize;

	wayland_api_state WaylandApi;
	wayland_state	  Wayland;
#endif
};
