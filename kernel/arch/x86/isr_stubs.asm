; SPDX-License-Identifier: MIT
;
; VisualOS - isr_stubs.asm
;
; Purpose:
;   Raw ISR/IRQ entry stubs for all 256 vectors.
;
; Responsibility:
;   Saves CPU state and dispatches into the common C handler.
;
; Milestone:
;   M2 - Interrupts and Timer
;
; Frame layout delivered to isr_handler (low to high address):
;   gs, fs, es, ds, eax, ecx, edx, ebx, esp, ebp, esi, edi,
;   int_no, err_code, eip, cs, eflags, user_esp, user_ss

bits 32
section .text

extern isr_handler

; For vectors without a CPU-pushed error code, push a dummy
; error code so every frame is uniform.
%macro ISR_NOERR 1
    global isr%1
    isr%1:
        push dword 0
        push dword %1
        jmp isr_common_stub
%endmacro

; Vectors with a CPU-pushed error code must not push a dummy.
%macro ISR_ERR 1
    global isr%1
    isr%1:
        push dword %1
        jmp isr_common_stub
%endmacro

; ------------------------------------------------------------------
; CPU exceptions (vectors 0..31)
; ------------------------------------------------------------------

ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR    8
ISR_NOERR 9
ISR_ERR    10
ISR_ERR    11
ISR_ERR    12
ISR_ERR    13
ISR_ERR    14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR    17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_ERR    21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_NOERR 29
ISR_NOERR 30
ISR_NOERR 31

; ------------------------------------------------------------------
; IRQs and unused vectors (32..255); none push an error code.
; ------------------------------------------------------------------

%assign vector 32
%rep 224
    ISR_NOERR vector
    %assign vector vector + 1
%endrep

; ------------------------------------------------------------------
; Common entry: save the full CPU register frame and call C code.
; ------------------------------------------------------------------

isr_common_stub:
    pusha
    push ds
    push es
    push fs
    push gs

    mov eax, esp
    push eax                ; argument: pointer to the frame
    call isr_handler
    add esp, 4

    pop gs
    pop fs
    pop es
    pop ds
    popa

    add esp, 8              ; drop error code and vector number
    iret

; ------------------------------------------------------------------
; Dispatch table of stub linear addresses, consumed by idt.c.
; ------------------------------------------------------------------

section .data
align 4

global isr_stub_table

isr_stub_table:
    %assign index 0
    %rep 256
        dd isr%+index
        %assign index index + 1
    %endrep