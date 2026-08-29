/* SPDX-License-Identifier: MIT
 *
 * VisualOS - pic.c
 *
 * Purpose:
 *   Implements the 8259 Programmable Interrupt Controller.
 *
 * Responsibility:
 *   Remaps IRQ vectors above the CPU exception range, masks all
 *   IRQs at boot, and provides mask/EOI control.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#include "pic.h"

#include <stdint.h>

#include "io.h"

#define PIC_ICW1_INIT         0x11
#define PIC_ICW3_MASTER_SLAVE 0x04
#define PIC_ICW4_8086         0x01

#define PIC_IRQ0_MASK         0xFE

void pic_initialize(void)
{
    outb(PIC1_COMMAND, PIC_ICW1_INIT);
    io_wait();
    outb(PIC2_COMMAND, PIC_ICW1_INIT);
    io_wait();

    outb(PIC1_DATA, PIC1_VECTOR_OFFSET);
    io_wait();
    outb(PIC2_DATA, PIC2_VECTOR_OFFSET);
    io_wait();

    outb(PIC1_DATA, PIC_ICW3_MASTER_SLAVE);
    io_wait();
    outb(PIC2_DATA, 0x02);
    io_wait();

    outb(PIC1_DATA, PIC_ICW4_8086);
    io_wait();
    outb(PIC2_DATA, PIC_ICW4_8086);
    io_wait();

    /* Mask all IRQs, then leave only IRQ0 (PIT timer) unmasked. */
    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
    outb(PIC1_DATA, PIC_IRQ0_MASK);
}

void pic_send_eoi(uint8_t irq)
{
    if (irq >= 8)
    {
        outb(PIC2_COMMAND, 0x20);
    }

    outb(PIC1_COMMAND, 0x20);
}

void pic_unmask_irq(uint8_t irq)
{
    uint8_t mask;

    if (irq >= 8)
    {
        mask = inb(PIC2_DATA);
        mask &= (uint8_t)~(1 << (irq - 8));
        outb(PIC2_DATA, mask);
    }
    else
    {
        mask = inb(PIC1_DATA);
        mask &= (uint8_t)~(1 << irq);
        outb(PIC1_DATA, mask);
    }
}

void pic_mask_irq(uint8_t irq)
{
    uint8_t mask;

    if (irq >= 8)
    {
        mask = inb(PIC2_DATA);
        mask |= (uint8_t)(1 << (irq - 8));
        outb(PIC2_DATA, mask);
    }
    else
    {
        mask = inb(PIC1_DATA);
        mask |= (uint8_t)(1 << irq);
        outb(PIC1_DATA, mask);
    }
}