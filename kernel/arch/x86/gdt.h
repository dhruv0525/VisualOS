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

/*
 * Selector of the kernel ring 0 code segment.
 */
#define GDT_KERNEL_CODE_SEL 0x08

/*
 * Selector of the kernel ring 0 data segment.
 */
#define GDT_KERNEL_DATA_SEL 0x10

/*
 * Builds the flat kernel GDT (null, code, data) and installs it.
 *
 * Also reloads all segment registers to the new descriptors.
 */
void gdt_initialize(void);

#endif