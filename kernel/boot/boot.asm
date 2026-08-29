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
;     - Save the Multiboot2 boot info pointer (ebx) for the memory manager.
;     - Transfer execution to the C kernel.
;     - Halt safely if kernel_main() ever returns.
;
; Milestone:
;     M0-A2
;     M3 - Memory Management (boot info pointer save)

section .bss
align 16

stack_bottom:
    resb 16384          ; 16 KiB temporary kernel stack

stack_top:

global multiboot_info_ptr
multiboot_info_ptr:
    resd 1              ; Multiboot2 boot info pointer (set at _start)

section .text

global _start
extern kernel_main

_start:

    ; Initialize stack pointer
    mov esp, stack_top

    ; GRUB passes the Multiboot2 boot info pointer in ebx.
    ; Save it before calling into C.
    mov [multiboot_info_ptr], ebx

    ; Enter the C kernel
    call kernel_main

.hang:
    cli
    hlt
    jmp .hang