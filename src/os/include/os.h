/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <shared.h>

typedef struct os_state os_state;

exported [[gnu::malloc, clang::ownership_returns(os, 1)]] void * nullable
OsAlloc(usize Size);
exported [[clang::ownership_takes(os, 1)]] void
OsFree(void * nonnull Data, usize Size);

exported pure usize GetOsPageSize();

exported void OsInit();
exported noreturn void OsExit(s32 Code);

exported extern os_state G_Os;
