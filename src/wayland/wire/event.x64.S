.intel_syntax noprefix
.section .text

.global CallHandler
.hidden CallHandler
.type CallHandler, @function
CallHandler:
	push rbp
	mov  rbp, rsp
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
	ret
.size CallHandler, . - CallHandler
