; SPDX-License-Identifier: MIT
;
; VisualOS - syscall_isr.asm
;
; Purpose:
;   int 0x80 entry stub.
;
; Responsibility:
;   Transfers control from user mode into the syscall dispatcher, then
;   returns to ring 3 with the syscall result in EAX.
;
; Milestone:
;   M5 - System Calls and User Mode
;
; Frame delivered to syscall_dispatch matches struct interrupt_frame:
;   gs, fs, es, ds, eax, ecx, edx, ebx, esp, ebp, esi, edi,
;   int_no, err_code, eip, cs, eflags, user_esp, user_ss

bits 32
section .text

; void syscall_isr(void)
global syscall_isr
extern syscall_dispatch

; On entry (ring3 -> ring0 via int 0x80) the CPU has pushed onto the
; ring0 kernel stack (TSS.esp0), lowest to highest:
;   eip, cs, eflags, user_esp, user_ss
; and ESP points at eip. We push the remaining 14 dwords BELOW that so
; the total matches struct interrupt_frame (low to high):
;   gs, fs, es, ds, eax, ecx, edx, ebx, esp, ebp, esi, edi,
;   int_no, err_code, eip, cs, eflags, user_esp, user_ss

syscall_isr:
    ; Push the 14 dwords such that gs ends up at the LOWEST address.
    ; Order below is highest-first so gs (pushed last) is lowest.
    push dword 0            ; err_code
    push dword 0x80         ; int_no
    push edi
    push esi
    push ebp
    push esp                ; esp slot
    push ebx
    push edx
    push ecx
    push eax
    push ds
    push es
    push fs
    push gs                 ; lowest -> offset 0 of struct

    ; ESP now points at gs (frame base). Pass it to the dispatcher.
    mov ebx, esp
    push ebx
    call syscall_dispatch
    add esp, 4

    ; EAX holds the syscall result; store it into the saved user EAX
    ; slot (offset 0x10 = the eax we pushed) so the epilogue restores it.
    mov [esp + 0x10], eax

    ; Rebuild the live register file from the saved frame, low to high.
    pop gs
    pop fs
    pop es
    pop ds
    pop eax                 ; syscall result
    pop ecx
    pop edx
    pop ebx
    ; Skip esp, ebp, esi, edi, int_no, err_code = 6 dwords.
    add esp, 24

    ; ESP now points at the CPU-pushed eip; iret returns to ring 3.
    iret
