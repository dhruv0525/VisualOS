/* SPDX-License-Identifier: MIT
 *
 * VisualOS - gdt.c
 *
 * Purpose:
 *   Implements the kernel Global Descriptor Table.
 *
 * Responsibility:
 *   Builds the flat kernel code/data descriptors and installs
 *   the GDT on the CPU.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#include "gdt.h"

#include <stdint.h>
#include <stddef.h>

/*
 * Packed 64-bit segment descriptor.
 */
struct gdt_entry
{
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_middle;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;

} __attribute__((packed));

/*
 * 48-bit pseudo-descriptor consumed by lgdt.
 */
struct gdt_ptr
{
    uint16_t limit;
    uint32_t base;

} __attribute__((packed));

/*
 * Executes lgdt and reloads the segment registers
 * (implemented in gdt_flush.asm).
 */
extern void gdt_flush(uint32_t gdt_ptr_address);

static struct gdt_entry gdt_entries[3];
static struct gdt_ptr gdt_pointer;

/*
 * Fills one segment descriptor.
 */
static void gdt_set_entry(
    size_t index,
    uint32_t base,
    uint32_t limit,
    uint8_t access,
    uint8_t granularity)
{
    struct gdt_entry* entry = &gdt_entries[index];

    entry->limit_low   = (uint16_t)(limit & 0xFFFF);
    entry->base_low    = (uint16_t)(base & 0xFFFF);
    entry->base_middle = (uint8_t)((base >> 16) & 0xFF);
    entry->access      = access;
    entry->granularity = (uint8_t)(granularity | ((limit >> 16) & 0x0F));
    entry->base_high   = (uint8_t)((base >> 24) & 0xFF);
}

void gdt_initialize(void)
{
    gdt_pointer.limit = sizeof(gdt_entries) - 1;
    gdt_pointer.base  = (uint32_t)(uintptr_t)&gdt_entries[0];

    gdt_set_entry(0, 0, 0, 0, 0);
    gdt_set_entry(1, 0, 0xFFFFF, 0x9A, 0xC0);
    gdt_set_entry(2, 0, 0xFFFFF, 0x92, 0xC0);

    gdt_flush((uint32_t)(uintptr_t)&gdt_pointer);
}