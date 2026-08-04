; SPDX-License-Identifier: MIT
;
; VisualOS
;
; File: boot.asm
; Purpose:
;     Kernel entry point after GRUB transfers control.
;
; Responsibilities:
;     - Initialize the temporary kernel stack.
;     - Transfer execution to the C kernel.
;     - Halt safely if kernel_main() ever returns.
;
; Milestone:
;     M0-A2

section .bss
align 16

stack_bottom:
    resb 16384          ; 16 KiB temporary kernel stack

stack_top:

section .text

global _start
extern kernel_main

_start:

    ; Initialize stack pointer
    mov esp, stack_top

    ; Enter the C kernel
    call kernel_main

.hang:
    cli
    hlt
    jmp .hang