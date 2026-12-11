/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "timeout.h"

#include <platform/linux/linux.h>
#include <platform/platform.h>
#include <shared.h>

timeout
StartTimeout(s32 Milli)
{
	timeout Result = {Milli, (u64) Milli * 1000000ull, 0};

	if (Milli > 0) {
		sys_timespec Start;
		Sys_GetClockTime(SYS_CLOCK_MONOTONIC, &Start);
		Result.StartNano = Start.Nano + Start.Seconds * 1000000000ull;
	}

	return Result;
}

bool
TimeoutRemainingNano(timeout Timeout, u64 *Remaining)
{
	Assert(Remaining);
	if (!Timeout.Milli) return false;

	sys_timespec Current;
	Sys_GetClockTime(SYS_CLOCK_MONOTONIC, &Current);
	u64 CurrentNano = Current.Nano + Current.Seconds * 1000000000ull;
	u64 ElapsedNano = CurrentNano - Timeout.StartNano;
	if (ElapsedNano >= Timeout.Nano) return false;

	*Remaining = Timeout.Nano - ElapsedNano;
	return true;
}

bool
TimeoutRemainingMilli(timeout Timeout, s32 *Remaining)
{
	Assert(Remaining);
	u64 RemainingNano;
	if (!TimeoutRemainingNano(Timeout, &RemainingNano)) return false;
	*Remaining = (RemainingNano + 999999ull) / 1000000ull;
	return true;
}

bool
TimeoutRemainingTimespec(timeout Timeout, sys_timespec *Remaining)
{
	Assert(Remaining);
	u64 RemainingNano;
	if (!TimeoutRemainingNano(Timeout, &RemainingNano)) return false;
	Remaining->Nano	   = RemainingNano % 1000000000ull;
	Remaining->Seconds = RemainingNano / 1000000000ull;
	return true;
}

bool
TimeoutExpired(timeout Timeout)
{
	u64 Nano;
	if (Timeout.Milli < 0) return false;
	return !TimeoutRemainingNano(Timeout, &Nano);
}
