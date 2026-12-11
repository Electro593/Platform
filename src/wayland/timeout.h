/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <platform/linux/linux.h>
#include <shared.h>

typedef struct timeout {
	s32 Milli;
	u64 Nano;
	u64 StartNano;
} timeout;

timeout StartTimeout(s32 Milli);

bool TimeoutRemainingNano(timeout Timeout, u64 *Remaining);
bool TimeoutRemainingMilli(timeout Timeout, s32 *Remaining);
bool TimeoutRemainingTimespec(timeout Timeout, sys_timespec *Remaining);

bool TimeoutExpired(timeout Timeout);
