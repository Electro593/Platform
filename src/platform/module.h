/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <platform/shared.h>
#include <shared.h>

extern platform_state _G;

api(platform) void Platform_OpenModuleBackend(platform_module *Module);
api(platform) bool Platform_IsModuleBackendOpened(platform_module *Module);
api(platform) void Platform_GetProcAddress(
	platform_module *Module,
	const char		*Name,
	void		   **ProcOut
);
api(platform) void Platform_CloseModuleBackend(platform_module *Module);
