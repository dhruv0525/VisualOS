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
#include "../events/event_emit.h"
#include "../events/event_transport.h"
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
        event_transport_drain_all();
        asm volatile("hlt");
    }
}

void scheduler_tick(void)
{
    if (process_current() != NULL)
    {
        struct process* cur = process_current();

        /* Emit a context-switch event for the process being descheduled,
         * then drain any queued event frames without blocking. This is
         * safe from the timer ISR context. */
        emit_event(MODULE_SCHEDULER, SEVERITY_DEBUG, EVENT_PROCESS_SWITCH,
                   cur->pid, 0u, 0u, 0u, 0u);
        (void)cur;

        event_transport_drain_nonblocking();

        process_yield();
    }
}