/* SPDX-License-Identifier: MIT
 *
 * VisualOS - timer.c
 *
 * Purpose:
 *   Implements the PIT timer driver.
 *
 * Responsibility:
 *   Programs PIT channel 0, registers the IRQ0 handler, counts
 *   timer ticks, and drives the scheduler's preemption tick in
 *   later milestones.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#include "timer.h"

#include <stdint.h>

#include "../arch/x86/io.h"
#include "../arch/x86/pic.h"
#include "../events/event_emit.h"
#include "../interrupts/interrupt_manager.h"
#include "../process/process.h"
#include "../scheduler/scheduler.h"

#define PIT_CHANNEL0_DATA 0x40
#define PIT_COMMAND       0x43
#define PIT_FREQUENCY     1193182

#define PIT_C0_MODE3_LATCH 0x36

#define TIMER_IRQ      0
#define TIMER_VECTOR   (PIC1_VECTOR_OFFSET + TIMER_IRQ)

/*
 * Emit an EVENT_INTERRUPT sample once every this many ticks (100 Hz
 * timer => once per second). Full per-tick instrumentation would flood
 * the ring, so the interrupt/timer signal is sampled at a bounded rate.
 */
#define TIMER_EVENT_INTERVAL 100u

static volatile uint32_t tick_count = 0;

/*
 * IRQ0 handler registered with the interrupt manager.
 */
static void timer_handler(void)
{
    tick_count++;

    if ((tick_count % TIMER_EVENT_INTERVAL) == 0u)
    {
        emit_event(MODULE_INTERRUPT, SEVERITY_DEBUG, EVENT_INTERRUPT,
                   (process_current() != NULL) ? process_current()->pid
                                                : EVENT_PID_NONE,
                   TIMER_VECTOR,
                   tick_count,
                   0u,
                   0u);
    }

    scheduler_tick();
}

void timer_initialize(uint32_t frequency_hz)
{
    const uint32_t divisor = PIT_FREQUENCY / frequency_hz;

    outb(PIT_COMMAND, PIT_C0_MODE3_LATCH);
    outb(PIT_CHANNEL0_DATA, (uint8_t)(divisor & 0xFF));
    outb(PIT_CHANNEL0_DATA, (uint8_t)((divisor >> 8) & 0xFF));

    tick_count = 0;

    interrupt_manager_register(TIMER_VECTOR, timer_handler);
    pic_unmask_irq(TIMER_IRQ);
}

uint32_t timer_ticks(void)
{
    return tick_count;
}