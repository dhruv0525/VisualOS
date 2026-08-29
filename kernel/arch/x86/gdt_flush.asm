; SPDX-License-Identifier: MIT
;
; VisualOS - gdt_flush.asm
;
; Purpose:
;   Low-level GDT register load routine.
;
; Responsibility:
;   Executes LGDT and reloads all data segments plus CS.
;
; Milestone:
;   M2 - Interrupts and Timer

bits 32
section .text

global gdt_flush

; void gdt_flush(uint32_t gdt_ptr_address)
gdt_flush:
    mov eax, [esp + 4]
    lgdt [eax]

    mov ax, 0x10            ; kernel data selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    jmp 0x08:.flush         ; reload code segment

.flush:
    ret