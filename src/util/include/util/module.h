/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/**
 * @defgroup util util
 * @brief Shared utilities and libc replacements for Platform modules.
 */

/**
 * @defgroup util_os util_os
 * @ingroup util
 * @brief Utilities for interacting with OS primitives.
 */

#pragma once

#include <shared.h>
#include <util/tls.h>

struct stack;

typedef struct util_state {
	usize StackSize;
	tls	  Tls;
} util_state;

typedef struct util_tls {
	struct stack *Stack;
} util_tls;

api(util) extern util_state G_Util;
