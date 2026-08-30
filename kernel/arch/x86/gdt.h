/* SPDX-License-Identifier: MIT
 *
 * VisualOS - gdt.h
 *
 * Purpose:
 *   Public API for the kernel Global Descriptor Table.
 *
 * Responsibility:
 *   Declares the GDT installation entry point and the selector
 *   constants used by the rest of the interrupt infrastructure.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#ifndef VISUALOS_GDT_H
#define VISUALOS_GDT_H

#include <stdint.h>

/*
 * Selector of the kernel ring 0 code segment.
 */
#define GDT_KERNEL_CODE_SEL 0x08

/*
 * Selector of the kernel ring 0 data segment.
 */
#define GDT_KERNEL_DATA_SEL 0x10

/*
 * Selector of the Task State Segment (index 3, TI=0, RPL=0).
 */
#define GDT_TSS_SEL 0x18

/*
 * Packed 128-bit system segment descriptor (for TSS).
 */
struct gdt_system_entry
{
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_middle;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
    uint32_t base_upper;
    uint32_t reserved;

} __attribute__((packed));

/*
 * Builds the flat kernel GDT (null, code, data, TSS) and installs it.
 *
 * Also reloads all segment registers to the new descriptors.
 */
void gdt_initialize(void);

/*
 * Returns a pointer to the TSS system segment descriptor in the GDT.
 */
struct gdt_system_entry* gdt_get_tss_descriptor(void);

#endif