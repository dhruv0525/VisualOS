/* SPDX-License-Identifier: MIT
 *
 * VisualOS - scheduler.h
 *
 * Purpose:
 *   Declares the scheduler API.
 *
 * Responsibility:
 *   Defines the ready-queue and scheduling entry points.
 *
 * Milestone:
 *   M4 - Process Management
 */

#ifndef VISUALOS_SCHEDULER_H
#define VISUALOS_SCHEDULER_H

#include <stdint.h>

#include "../process/process.h"

/*
 * Initializes the scheduler.
 */
void scheduler_initialize(void);

/*
 * Starts the scheduler and begins process execution.
 * Does not return.
 */
void scheduler_start(void) __attribute__((noreturn));

/*
 * Called from the timer interrupt to preempt the current process.
 */
void scheduler_tick(void);

/*
 * Schedules the next runnable process.
 */
void schedule(void);

#endif