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

global tables_load
tables_load:
    lgdt [rdi]
    push 8
    lea rax, [rel .reload]
    push rax
    retfq
.reload:
    mov ax, 16
    mov ss, ax
    mov ds, ax
    mov es, ax
    xor eax, eax
    mov fs, ax
    mov gs, ax
    mov ax, 40
    ltr ax
    lidt [rsi]
    ret

extern interrupt
%assign n 0
%rep 256
isr%+n:
%if n != 8 && (n < 10 || n > 14) && n != 17 && n != 21 && n != 29 && n != 30
    push 0
%endif
    push n
    jmp isr_save
%assign n n+1
%endrep

isr_save:
    cld
    push rax
    push rbx
    push rcx
    push rdx
    push rbp
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    push gs
    push fs
    xor eax, eax
    mov ax, es
    push rax
    mov ax, ds
    push rax
    mov rdi, rsp
    call interrupt
    mov rsp, rax
    pop rax
    mov ds, ax
    pop rax
    mov es, ax
    pop fs
    pop gs
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rbp
    pop rdx
    pop rcx
    pop rbx
    pop rax
    add rsp, 16
    iretq

section .rodata
global stubs
stubs:
%assign n 0
%rep 256
    dq isr%+n
%assign n n+1
%endrep

section .text
global probe_write, probe_return
probe_write:
    mov byte [rdi], 1
probe_return:
    ret

section .rodata
global abi_probe, abi_end
abi_probe:
    xor eax, eax
    int 128
    cmp rax, rdi
    jne .fail
    mov eax, 2
    int 128
    cmp rax, -1
    jne .fail
    mov rax, -1
    int 128
    cmp rax, -38
    jne .fail
    xor edi, edi
    mov eax, 4
    int 128
    cmp rax, -22
    jne .fail
    mov eax, 5
    int 128
.fail:
    ud2
abi_end:
