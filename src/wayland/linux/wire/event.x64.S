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
.global CallHandler
.hidden CallHandler
.type CallHandler, @function
CallHandler:
	.cfi_startproc
	push rbp
	.cfi_def_cfa_offset 16
	.cfi_offset rbp, -16
	mov  rbp, rsp
	.cfi_def_cfa_register rbp
	push rcx
	sub  rsp, rdx
	mov  rdx, rsp
	call FillCallHandlerStack
	pop  rdi
	pop  rsi
	pop  rdx
	pop  rcx
	pop  r8
	pop  r9
	call [rbp - 8]
	leave
	.cfi_def_cfa rsp, 8
	ret
	.cfi_endproc
.size CallHandler, . - CallHandler
