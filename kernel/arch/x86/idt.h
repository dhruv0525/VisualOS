/* SPDX-License-Identifier: MIT
 *
 * VisualOS - idt.h
 *
 * Purpose:
 *   Public API for the kernel Interrupt Descriptor Table.
 *
 * Responsibility:
 *   Declares IDT structure layout, gate installation, and the
 *   IDT installation entry point.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#ifndef VISUALOS_IDT_H
#define VISUALOS_IDT_H

#include <stdint.h>

/*
 * Number of IDT entries (x86 vectors 0..255).
 */
#define IDT_ENTRY_COUNT 256

/*
 * 64-bit packed interrupt/trap gate descriptor.
 */
struct idt_entry
{
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  zero;
    uint8_t  type_attr;
    uint16_t offset_high;

} __attribute__((packed));

/*
 * 48-bit pseudo-descriptor consumed by lidt.
 */
struct idt_ptr
{
    uint16_t limit;
    uint32_t base;

} __attribute__((packed));

/*
 * Installs an interrupt gate for the given vector.
 */
void idt_set_gate(
    uint8_t vector,
    uint32_t offset,
    uint16_t selector,
    uint8_t type_attr);

/*
 * Builds a fully populated 256-entry IDT (all vectors backed by
 * the assembly ISR stubs) and installs it on the CPU.
 */
void idt_initialize(void);

#endif