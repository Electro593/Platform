/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <util/intrin.h>
#include <util/memory.h>

#ifndef INCLUDE_HEADER
#define INCLUDE_HEADER
#define _DEFINED_INCLUDE_HEADER
#endif

#include "string.c"

#ifdef _DEFINED_INCLUDE_HEADER
#undef INCLUDE_HEADER
#undef _DEFINED_INCLUDE_HEADER
#endif

#define EXPORT(R, N, ...) global R (*N)(__VA_ARGS__);
#define X				  STRING_FUNCS
#include "x.h"
