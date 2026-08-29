/* SPDX-License-Identifier: MIT
 *
 * VisualOS - pic.h
 *
 * Purpose:
 *   Public API for the 8259 Programmable Interrupt Controller.
 *
 * Responsibility:
 *   Declares PIC remap, masking, and end-of-interrupt control.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#ifndef VISUALOS_PIC_H
#define VISUALOS_PIC_H

#include <stdint.h>

/*
 * PIC I/O base ports.
 */
#define PIC1_PORT 0x20
#define PIC2_PORT 0xA0

#define PIC1_COMMAND PIC1_PORT
#define PIC1_DATA    (PIC1_PORT + 1)

#define PIC2_COMMAND PIC2_PORT
#define PIC2_DATA    (PIC2_PORT + 1)

/*
 * Vector offsets used when remapping IRQs above the CPU
 * exception range (0..31).
 */
#define PIC1_VECTOR_OFFSET 0x20
#define PIC2_VECTOR_OFFSET 0x28

/*
 * Remaps the PIC so IRQs do not collide with CPU exceptions,
 * masks all IRQs, and unmask()es IRQ0 (the PIT timer).
 */
void pic_initialize(void);

/*
 * Acknowledges an IRQ by sending the EOI command(s).
 * Slave IRQs (8..15) require EOI on both PICs.
 */
void pic_send_eoi(uint8_t irq);

/*
 * Enables the given IRQ by clearing its mask bit.
 */
void pic_unmask_irq(uint8_t irq);

/*
 * Disables the given IRQ by setting its mask bit.
 */
void pic_mask_irq(uint8_t irq);

#endif