/* SPDX-License-Identifier: MIT
 *
 * VisualOS - tss.c
 *
 * Purpose:
 *   Implements TSS setup and installation.
 *
 * Responsibility:
 *   Configures the TSS for ring 0 kernel stack switching.
 *
 * Milestone:
 *   M4 - Process Management
 *   M5 - System Calls and User Mode
 */

#include "tss.h"

#include <stdint.h>
#include <stddef.h>

#include "gdt.h"

/*
 * The kernel's TSS instance.
 */
struct tss_entry kernel_tss;

/*
 * Flushes the Task Register (implemented in assembly).
 */
extern void tss_flush(uint16_t tss_selector);

void tss_initialize(void)
{
    kernel_tss.prev_tss = 0;
    kernel_tss.esp0 = 0;
    kernel_tss.ss0 = GDT_KERNEL_DATA_SEL;
    kernel_tss.esp1 = 0;
    kernel_tss.ss1 = 0;
    kernel_tss.esp2 = 0;
    kernel_tss.ss2 = 0;
    kernel_tss.cr3 = 0;
    kernel_tss.eip = 0;
    kernel_tss.eflags = 0;
    kernel_tss.eax = 0;
    kernel_tss.ecx = 0;
    kernel_tss.edx = 0;
    kernel_tss.ebx = 0;
    kernel_tss.esp = 0;
    kernel_tss.ebp = 0;
    kernel_tss.esi = 0;
    kernel_tss.edi = 0;
    kernel_tss.es = 0;
    kernel_tss.cs = 0;
    kernel_tss.ss = 0;
    kernel_tss.ds = 0;
    kernel_tss.fs = 0;
    kernel_tss.gs = 0;
    kernel_tss.ldt = 0;
    kernel_tss.trap = 0;
    kernel_tss.iomap_base = sizeof(struct tss_entry);

    struct gdt_system_entry* tss_desc = gdt_get_tss_descriptor();
    uint32_t base = (uint32_t)(uintptr_t)&kernel_tss;
    uint32_t limit = sizeof(struct tss_entry) - 1;

    tss_desc->limit_low = (uint16_t)(limit & 0xFFFF);
    tss_desc->base_low = (uint16_t)(base & 0xFFFF);
    tss_desc->base_middle = (uint8_t)((base >> 16) & 0xFF);
    tss_desc->access = 0x89;
    tss_desc->granularity = (uint8_t)(((limit >> 16) & 0x0F) | 0x00);
    tss_desc->base_high = (uint8_t)((base >> 24) & 0xFF);
    tss_desc->base_upper = 0;
    tss_desc->reserved = 0;

    tss_flush(GDT_TSS_SEL);
}

void tss_set_kernel_stack(uint32_t stack_top)
{
    kernel_tss.esp0 = stack_top;
}