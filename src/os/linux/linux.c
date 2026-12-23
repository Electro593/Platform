/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <linux.h>
#include <shared.h>

#ifdef X64

	// rdi, rsi, rdx, rcx, r8, r9 -> rdi, rsi, rdx, r10, r8, r9
	#define SYSCALL(Id, N, R, ...)                    \
		R __attribute__((naked)) Sys_##N(__VA_ARGS__) \
		{                                             \
			__asm__("mov eax, " #Id                   \
					"\n"                              \
					"mov r10, rcx	\n"                 \
					"syscall		\n"                     \
					"ret			\n");             \
		}
LINUX_SYSCALLS
	#undef SYSCALL

#endif
