; SPDX-License-Identifier: MIT
;
; VisualOS - tss_flush.asm
;
; Purpose:
;   Assembly stub to load the Task Register.
;
; Responsibility:
;   Executes LTR with the TSS selector.
;
; Milestone:
;   M4 - Process Management

global tss_flush

section .text

tss_flush:
    push ebp
    mov  ebp, esp
    mov  ax, [ebp + 8]
    ltr  ax
    pop  ebp
    ret