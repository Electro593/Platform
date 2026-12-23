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

#include "syscall.x64.h"

#define X(I, N, ...)                \
    .p2align 4;                     \
    .global Sys_##N;                \
    .type Sys_##N, @function;       \
    Sys_##N:;                       \
        .cfi_startproc;             \
        mov eax, I;                 \
        mov r10, rcx;               \
        syscall;                    \
        ret;                        \
        .cfi_endproc;               \
    .size Sys_##N, . - Sys_##N;
LINUX_SYSCALLS(X)
#undef X
