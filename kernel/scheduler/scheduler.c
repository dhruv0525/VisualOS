/* SPDX-License-Identifier: MIT
 *
 * VisualOS - scheduler.c
 *
 * Purpose:
 *   Implements the round-robin scheduler.
 *
 * Responsibility:
 *   Selects the next runnable process on timer preemption.
 *
 * Milestone:
 *   M4 - Process Management
 */

#include "scheduler.h"

#include <stdint.h>
#include <stddef.h>

#include "../process/process.h"
#include "../arch/x86/isr.h"
#include "../drivers/timer.h"
#include "../interrupts/interrupt_manager.h"
#include "../diagnostics/panic.h"

void scheduler_initialize(void)
{
    /* Timer handler (in timer.c) calls scheduler_tick() */
}

void scheduler_start(void)
{
    if (process_current() == NULL)
    {
        schedule();
    }

    asm volatile("sti");
    for (;;)
    {
        asm volatile("hlt");
    }
}

void scheduler_tick(void)
{
    if (process_current() != NULL)
    {
        process_yield();
    }
}