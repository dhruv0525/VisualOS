/* SPDX-License-Identifier: MIT
 *
 * VisualOS - idt.c
 *
 * Purpose:
 *   Implements the kernel Interrupt Descriptor Table.
 *
 * Responsibility:
 *   Builds the 256-entry IDT backed by the assembly ISR stubs
 *   and installs it on the CPU.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#include "idt.h"

#include <stdint.h>

#include "../../lib/string.h"
#include "gdt.h"

/*
 * Encodes type_attr as a present, ring 0, 32-bit interrupt gate.
 */
#define IDT_ATTR_INTERRUPT_GATE 0x8E

/*
 * Address table exported by isr_stubs.asm; entry i holds the
 * linear address of the stub for vector i.
 */
extern void* isr_stub_table[IDT_ENTRY_COUNT];

/*
 * Executes lidt (implemented in idt_flush.asm).
 */
extern void idt_flush(uint32_t idt_ptr_address);

static struct idt_entry idt_entries[IDT_ENTRY_COUNT];
static struct idt_ptr idt_pointer;

void idt_set_gate(
    uint8_t vector,
    uint32_t offset,
    uint16_t selector,
    uint8_t type_attr)
{
    struct idt_entry* entry = &idt_entries[vector];

    entry->offset_low  = (uint16_t)(offset & 0xFFFF);
    entry->selector    = selector;
    entry->zero        = 0;
    entry->type_attr   = type_attr;
    entry->offset_high = (uint16_t)((offset >> 16) & 0xFFFF);
}

void idt_initialize(void)
{
    idt_pointer.limit = sizeof(idt_entries) - 1;
    idt_pointer.base  = (uint32_t)(uintptr_t)&idt_entries[0];

    memset(&idt_entries[0], 0, sizeof(idt_entries));

    for (uint32_t vector = 0; vector < IDT_ENTRY_COUNT; vector++)
    {
        idt_set_gate(
            (uint8_t)vector,
            (uint32_t)(uintptr_t)isr_stub_table[vector],
            GDT_KERNEL_CODE_SEL,
            IDT_ATTR_INTERRUPT_GATE);
    }

    idt_flush((uint32_t)(uintptr_t)&idt_pointer);
}