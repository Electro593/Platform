.intel_syntax noprefix
.section .text

.global Platform_Entry
.type Platform_Entry, @function
Platform_Entry:
	xor  rbp, rbp
	mov  rdi, [rsp]
	lea  rsi, [rsp + 8]
	lea  rdx, [rsp + rdi * 8 + 16]
	call Platform_CEntry
	ud2
.size Platform_Entry, . - Platform_Entry

.global ThreadEntry
.hidden ThreadEntry
.type ThreadEntry, @function
ThreadEntry:
	add  rsp, 8
	pop  rdi
	pop  rax
	mov  rbp, rsp
	call [rax]
	mov  rdi, rax
	call Sys_Exit
	ud2
.size ThreadEntry, . - ThreadEntry
