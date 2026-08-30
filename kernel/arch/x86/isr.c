/* SPDX-License-Identifier: MIT
 *
 * VisualOS - isr.c
 *
 * Purpose:
 *   Implements the common x86 ISR dispatch logic.
 *
 * Responsibility:
 *   Routes CPU exceptions to the panic path and hardware IRQs
 *   through the interrupt manager, acknowledging the 8259 PIC
 *   after IRQ handlers complete.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#include "isr.h"

#include <stdint.h>

#include "../../diagnostics/panic.h"
#include "../../interrupts/interrupt_manager.h"
#include "../../lib/printf.h"
#include "../../memory/page_fault.h"
#include "pic.h"

/*
 * IRQs live on vectors PIC1_VECTOR_OFFSET..PIC2_VECTOR_OFFSET+7.
 */
#define IRQ_VECTOR_START (PIC1_VECTOR_OFFSET)
#define IRQ_VECTOR_END   (PIC2_VECTOR_OFFSET + 8)

void isr_handler(struct interrupt_frame* frame)
{
    if (frame->int_no < 32)
    {
        if (frame->int_no == 14)
        {
            page_fault_handle(frame);
        }

        kprintf(
            "Unhandled CPU exception: vector=%u error=%u\n",
            frame->int_no,
            frame->err_code);

        panic("CPU exception");
    }
    else
    {
        /* Send EOI before dispatch so that a context switch inside
         * the handler (e.g., timer preemption) does not leave the PIC
         * waiting for an EOI that will never be sent after the stack
         * switch. This matches the fix for M4 scheduler preemption. */
        if (frame->int_no >= IRQ_VECTOR_START &&
            frame->int_no < IRQ_VECTOR_END)
        {
            pic_send_eoi((uint8_t)(frame->int_no - IRQ_VECTOR_START));
        }

        interrupt_manager_dispatch(frame->int_no);
    }
}