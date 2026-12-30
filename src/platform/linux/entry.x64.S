/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

.intel_syntax noprefix
.section .note.GNU-stack,"",@progbits
.section .text

.p2align 4
.global Entry
.hidden Entry
.type Entry, @function
Entry:
	.cfi_startproc
	.cfi_undefined rip
	xor  rbp, rbp
	call Platform_CEntry
	ud2
	.cfi_endproc
.size Entry, . - Entry
