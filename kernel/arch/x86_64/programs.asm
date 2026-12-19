section .rodata
%macro image 2
align 8
global %1_start, %1_end
%1_start:
incbin %2
%1_end:
%endmacro
image init, "build/user/init.elf"
image worker, "build/user/worker.elf"
image fault, "build/user/fault.elf"
