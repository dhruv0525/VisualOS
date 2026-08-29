/* SPDX-License-Identifier: MIT
 *
 * VisualOS - interrupt_manager.c
 *
 * Purpose:
 *   Implements the architecture-independent interrupt dispatch.
 *
 * Responsibility:
 *   Maintains the 256-entry vector-to-handler table and invokes
 *   registered handlers when the arch/x86 layer dispatches a
 *   vector.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#include "interrupt_manager.h"

static interrupt_handler_t handlers[INTERRUPT_VECTOR_COUNT];

void interrupt_manager_register(
    uint8_t vector,
    interrupt_handler_t handler)
{
    handlers[vector] = handler;
}

void interrupt_manager_unregister(uint8_t vector)
{
    handlers[vector] = 0;
}

void interrupt_manager_dispatch(uint8_t vector)
{
    const interrupt_handler_t handler = handlers[vector];

    if (handler != 0)
    {
        handler();
    }
}