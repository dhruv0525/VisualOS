/* SPDX-License-Identifier: MIT
 *
 * VisualOS - timer.h
 *
 * Purpose:
 *   Public API for the PIT timer driver.
 *
 * Responsibility:
 *   Declares the tick counter and frequency configuration
 *   interface used by later scheduling milestones.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#ifndef VISUALOS_TIMER_H
#define VISUALOS_TIMER_H

#include <stdint.h>

/*
 * Configures PIT channel 0 for the requested frequency and
 * registers the timer IRQ handler.
 */
void timer_initialize(uint32_t frequency_hz);

/*
 * Returns the number of timer ticks since initialization.
 */
uint32_t timer_ticks(void);

#endif