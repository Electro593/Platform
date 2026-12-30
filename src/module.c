/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#if !__ELF__

	#if IS_MODULE
		#include <os/windows.h>

[[gnu::__section__(".CRT$XCA")]]
void (* const __xc_a[0])();
[[gnu::__section__(".CRT$XCZ")]]
void (* const __xc_z[0])();
[[gnu::__section__(".CRT$XTA")]]
void (* const __xt_a[0])();
[[gnu::__section__(".CRT$XTZ")]]
void (* const __xt_z[0])();

windows_bool
Entry(
	unused windows_hinstance InstDll,
	windows_dll_entry_reason Reason,
	unused windows_lpvoid	 Reserved
)
{
	switch (Reason) {
		case WINDOWS_DLL_PROCESS_ATTACH:
			auto Init = __xc_a;
			while (Init < __xc_z) {
				if (*Init) (*Init)();
				Init++;
			}
			break;
		case WINDOWS_DLL_PROCESS_DETACH:
			auto Fini = __xt_z;
			while (Fini > __xt_a) {
				Fini--;
				if (*Fini) (*Fini)();
			}
			break;
		default:
	}
	return true;
}
	#endif

	#if !IS_STATIC
		#include <shared.h>

s32 _fltused;
	#endif

#endif
