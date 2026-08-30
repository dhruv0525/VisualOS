; SPDX-License-Identifier: MIT
;
; VisualOS - context_switch.asm
;
; Purpose:
;   Low-level context switch routine.
;
; Responsibility:
;   Saves current process context, restores next process context.
;
; Milestone:
;   M4 - Process Management
;   M5 - System Calls and User Mode

global context_switch
global schedule

extern current_process
extern ready_list_pop
extern ready_list_add
extern tss_set_kernel_stack

%define GDT_KERNEL_DATA_SEL 0x10
%define GDT_KERNEL_CODE_SEL 0x08
%define PROCESS_STATE_READY 1
%define PROCESS_STATE_RUNNING 2

; struct process offsets (32-bit, packed):
;   pid:           0
;   state:         4
;   context:       8 (60 bytes)
;     edi:         8
;     esi:         12
;     ebp:         16
;     esp:         20
;     ebx:         24
;     edx:         28
;     ecx:         32
;     eax:         36
;     eflags:      40
;     eip:         44
;     cs:          48
;     ds:          52
;     es:          56
;     fs:          60
;     gs:          64
;   kernel_stack_top:  68
;   kernel_stack_phys: 72
;   kernel_stack_size: 76
;   entry_point:       80
;   next:              84
;   page_directory:    88   (M5: per-process address space, loaded into CR3)
;   user_eip:          92
;   user_esp:          96
;   user_eflags:       100
;   user_cs:           104
;   user_ss:           106
;   is_user:           108

section .text

; void context_switch(void)
; Called from schedule() to perform the actual context switch.
; This function does NOT return to the caller - it returns to the
; next process's context.
context_switch:
    push ebp
    mov  ebp, esp

    ; Save all general purpose registers (matching process_context order)
    push edi
    push esi
    push ebp
    push ebx
    push edx
    push ecx
    push eax

    ; Save segment registers
    push ds
    push es
    push fs
    push gs

    ; NOTE: We do NOT save EFLAGS here. The new process's EFLAGS is
    ; set up in its stack frame via the initial 0x200 value or via
    ; the process's own sti. The interrupt handler already saved
    ; the old EFLAGS on the kernel stack for preemption via ISR.

    ; Save current stack pointer into current_process->context.esp (offset 20)
    mov eax, [current_process]
    test eax, eax
    jz .no_current_cs

    mov [eax + 20], esp

.no_current_cs:
    ; Get next process from ready queue
    call ready_list_pop
    test eax, eax
    jz .idle_cs

    ; Set new current process
    mov [current_process], eax

    ; Switch to the new process's address space (page_directory at +88)
    mov ecx, [eax + 88]
    test ecx, ecx
    jz .skip_cr3_cs
    mov cr3, ecx
.skip_cr3_cs:

    ; Update TSS kernel stack (kernel_stack_top at offset 68)
    mov ebx, [eax + 68]
    push ebx
    call tss_set_kernel_stack
    add esp, 4
    mov eax, [current_process]   ; reload (caller-saved)

    ; Restore context
    mov esp, [eax + 20]   ; context.esp

    pop gs
    pop fs
    pop es
    pop ds

    pop eax
    pop ecx
    pop edx
    pop ebx
    pop ebp
    pop esi
    pop edi

    pop ebp
    ret

; Idle path - no runnable processes
.idle_cs:
    ; Re-enable interrupts and halt
    sti
    hlt
    jmp .idle_cs


; void schedule(void)
; Selects the next runnable process and switches to it.
; This is called from timer interrupt, yield, block, exit.
; Saves full CPU context (same layout as context_switch) so that
; process_create's initial frame matches the restore sequence.
schedule:
    push ebp
    mov  ebp, esp

    ; Save full context (must match context_switch save order)
    push edi
    push esi
    push ebp
    push ebx
    push edx
    push ecx
    push eax
    push ds
    push es
    push fs
    push gs

    ; Save current esp before clobbering via calls
    mov eax, [current_process]
    test eax, eax
    jz .no_current_to_save_sch
    mov [eax + 20], esp

.no_current_to_save_sch:
    ; If current process is RUNNING, move it to ready queue
    mov eax, [current_process]
    test eax, eax
    jz .no_current_to_requeue_sch

    mov byte [eax + 4], 1   ; state = PROCESS_STATE_READY (offset 4)
    push eax
    call ready_list_add
    add esp, 4

.no_current_to_requeue_sch:
    ; Get next process
    call ready_list_pop
    test eax, eax
    jz .no_runnable_sch

    ; Set new current
    mov [current_process], eax
    mov byte [eax + 4], 2   ; state = PROCESS_STATE_RUNNING

    ; Switch to the new process's address space (page_directory at +88)
    mov ecx, [eax + 88]
    test ecx, ecx
    jz .skip_cr3_sch
    mov cr3, ecx
.skip_cr3_sch:

    ; Update TSS kernel stack (kernel_stack_top at offset 68)
    mov ebx, [eax + 68]
    push ebx
    call tss_set_kernel_stack
    add esp, 4
    mov eax, [current_process]   ; reload (caller-saved)

    ; Restore context and return to it
    mov esp, [eax + 20]

    pop gs
    pop fs
    pop es
    pop ds

    pop eax
    pop ecx
    pop edx
    pop ebx
    pop ebp
    pop esi
    pop edi

    pop ebp
    ret

.no_runnable_sch:
    ; No runnable processes - restore saved context and idle
    ; We saved full context at entry; pop it to balance stack before halting
    pop gs
    pop fs
    pop es
    pop ds
    pop eax
    pop ecx
    pop edx
    pop ebx
    pop ebp
    pop esi
    pop edi
    pop ebp
    sti
    hlt
    ret
