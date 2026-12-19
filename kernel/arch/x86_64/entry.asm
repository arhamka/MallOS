bits 64
section .text
global _start
extern kernel_main

_start:
    cli
    cld
    ; Keep Limine's stack, aligning the call site for the SysV x86-64 ABI.
    and rsp, -16
    xor ebp, ebp
    call kernel_main
.halt:
    cli
    hlt
    jmp .halt
