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
.global Platform_Entry
.type Platform_Entry, @function
Platform_Entry:
	.cfi_startproc
	.cfi_undefined rip
	xor  rbp, rbp
	mov  rdi, [rsp]
	lea  rsi, [rsp + 8]
	lea  rdx, [rsp + rdi * 8 + 16]
	call Platform_CEntry
	ud2
	.cfi_endproc
.size Platform_Entry, . - Platform_Entry
