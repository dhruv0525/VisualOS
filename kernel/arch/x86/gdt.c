/* SPDX-License-Identifier: MIT
 *
 * VisualOS - gdt.c
 *
 * Purpose:
 *   Implements the kernel Global Descriptor Table.
 *
 * Responsibility:
 *   Builds the flat kernel code/data descriptors and TSS descriptor,
 *   and installs the GDT on the CPU.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 *   M4 - Process Management
 *   M5 - System Calls and User Mode
 */

#include "gdt.h"

#include <stdint.h>
#include <stddef.h>

#include "tss.h"

/*
 * Packed 64-bit segment descriptor (code/data).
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

/*
 * Executes ltr to load the Task Register
 * (implemented in tss_flush.asm).
 */
extern void tss_flush(uint16_t tss_selector);

/*
 * GDT layout:
 *  - Entry 0: null descriptor (8 bytes) at offset 0
 *  - Entry 1: kernel code (8 bytes) at offset 8
 *  - Entry 2: kernel data (8 bytes) at offset 16
 *  - Entry 3: TSS (16 bytes) at offset 24 (occupies indices 3..4)
 *  - Entry 5: user code (8 bytes) at offset 40
 *  - Entry 6: user data (8 bytes) at offset 48
 * Total size: 56 bytes (offset 0..55), limit = 55
 */
static uint8_t gdt_entries[56];
static struct gdt_ptr gdt_pointer;

/*
 * Fills one standard segment descriptor.
 */
static void gdt_set_entry(
    size_t index,
    uint32_t base,
    uint32_t limit,
    uint8_t access,
    uint8_t granularity)
{
    uint8_t* target = gdt_entries + index * 8;

    target[0] = (uint8_t)(limit & 0xFF);
    target[1] = (uint8_t)((limit >> 8) & 0xFF);
    target[2] = (uint8_t)(base & 0xFF);
    target[3] = (uint8_t)((base >> 8) & 0xFF);
    target[4] = (uint8_t)((base >> 16) & 0xFF);
    target[5] = access;
    target[6] = (uint8_t)(granularity | ((limit >> 16) & 0x0F));
    target[7] = (uint8_t)((base >> 24) & 0xFF);
}

static void gdt_set_tss_entry(size_t index, uint32_t base, uint32_t limit)
{
    uint8_t* target = gdt_entries + index * 8;  // TSS starts at offset 24 (3 * 8)

    target[0]  = (uint8_t)(limit & 0xFF);
    target[1]  = (uint8_t)((limit >> 8) & 0xFF);
    target[2]  = (uint8_t)(base & 0xFF);
    target[3]  = (uint8_t)((base >> 8) & 0xFF);
    target[4]  = (uint8_t)((base >> 16) & 0xFF);
    target[5]  = 0x89;
    target[6]  = (uint8_t)((limit >> 16) & 0x0F);
    target[7]  = (uint8_t)((base >> 24) & 0xFF);
    target[8]  = 0;
    target[9]  = 0;
    target[10] = 0;
    target[11] = 0;
    target[12] = 0;
    target[13] = 0;
    target[14] = 0;
    target[15] = 0;
}

struct gdt_system_entry* gdt_get_tss_descriptor(void)
{
    return (struct gdt_system_entry*)(gdt_entries + 24);
}

void gdt_initialize(void)
{
    gdt_pointer.limit = sizeof(gdt_entries) - 1;
    gdt_pointer.base  = (uint32_t)(uintptr_t)gdt_entries;

    gdt_set_entry(0, 0, 0, 0, 0);
    gdt_set_entry(1, 0, 0xFFFFF, 0x9A, 0xC0);   /* kernel code, DPL 0 */
    gdt_set_entry(2, 0, 0xFFFFF, 0x92, 0xC0);   /* kernel data, DPL 0 */
    gdt_set_entry(5, 0, 0xFFFFF, 0xFA, 0xC0);   /* user code, DPL 3 */
    gdt_set_entry(6, 0, 0xFFFFF, 0xF2, 0xC0);   /* user data, DPL 3 */

    extern struct tss_entry kernel_tss;
    gdt_set_tss_entry(3, (uint32_t)(uintptr_t)&kernel_tss, sizeof(struct tss_entry) - 1);

    gdt_flush((uint32_t)(uintptr_t)&gdt_pointer);
    tss_flush(GDT_TSS_SEL);
}