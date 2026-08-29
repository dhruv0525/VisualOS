; SPDX-License-Identifier: MIT
;
; VisualOS - idt_flush.asm
;
; Purpose:
;   Low-level IDT register load routine.
;
; Responsibility:
;   Executes LIDT.
;
; Milestone:
;   M2 - Interrupts and Timer

bits 32
section .text

global idt_flush

; void idt_flush(uint32_t idt_ptr_address)
idt_flush:
    mov eax, [esp + 4]
    lidt [eax]
    ret