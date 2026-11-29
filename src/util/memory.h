/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <shared.h>
#include <platform/shared.h>

#ifndef INCLUDE_HEADER
#define INCLUDE_HEADER
#define _DEFINED_INCLUDE_HEADER
#endif

#include "memory.c"

#ifdef _DEFINED_INCLUDE_HEADER
#undef INCLUDE_HEADER
#undef _DEFINED_INCLUDE_HEADER
#endif

#define EXPORT(R, N, ...) global R (*N)(__VA_ARGS__);
#define X				  MEMORY_FUNCS
#include "x.h"
