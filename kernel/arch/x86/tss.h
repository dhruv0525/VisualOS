/* SPDX-License-Identifier: MIT
 *
 * VisualOS - tss.h
 *
 * Purpose:
 *   Declares Task State Segment structures.
 *
 * Responsibility:
 *   Defines TSS layout used for kernel stack switching.
 *
 * Milestone:
 *   M4 - Process Management
 */

#ifndef VISUALOS_TSS_H
#define VISUALOS_TSS_H

#include <stdint.h>

/*
 * 32-bit Task State Segment structure.
 * Must be 4-byte aligned.
 */
struct tss_entry
{
    uint32_t prev_tss;
    uint32_t esp0;
    uint32_t ss0;
    uint32_t esp1;
    uint32_t ss1;
    uint32_t esp2;
    uint32_t ss2;
    uint32_t cr3;
    uint32_t eip;
    uint32_t eflags;
    uint32_t eax;
    uint32_t ecx;
    uint32_t edx;
    uint32_t ebx;
    uint32_t esp;
    uint32_t ebp;
    uint32_t esi;
    uint32_t edi;
    uint32_t es;
    uint32_t cs;
    uint32_t ss;
    uint32_t ds;
    uint32_t fs;
    uint32_t gs;
    uint32_t ldt;
    uint16_t trap;
    uint16_t iomap_base;

} __attribute__((packed));

/*
 * TSS selector in the GDT (index 3, TI=0, RPL=0 -> 0x18).
 */
#define GDT_TSS_SEL 0x18

/*
 * Initializes the TSS and installs its GDT descriptor.
 * Also loads the Task Register (TR).
 */
void tss_initialize(void);

/*
 * Updates the TSS kernel stack pointer (esp0).
 * Called when switching to a new process's kernel stack.
 */
void tss_set_kernel_stack(uint32_t stack_top);

#endif