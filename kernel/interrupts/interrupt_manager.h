/* SPDX-License-Identifier: MIT
 *
 * VisualOS - interrupt_manager.h
 *
 * Purpose:
 *   Declares the architecture-independent interrupt dispatch API.
 *
 * Responsibility:
 *   Defines the vector-to-handler registration contract, decoupled
 *   from the arch/x86 ISR entry stubs.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#ifndef VISUALOS_INTERRUPT_MANAGER_H
#define VISUALOS_INTERRUPT_MANAGER_H

#include <stdint.h>

/*
 * Number of x86 interrupt vectors (0..255).
 */
#define INTERRUPT_VECTOR_COUNT 256

/*
 * Signature of an interrupt handler registered with the manager.
 *
 * Handlers receive no CPU register context; the manager is kept
 * independent of the arch/x86 interrupt frame layout. Subsystems
 * that need architectural state must obtain it through their own
 * arch-facing interface.
 */
typedef void (*interrupt_handler_t)(void);

/*
 * Registers a handler for the given interrupt vector.
 *
 * Replaces any handler previously registered for the same vector.
 */
void interrupt_manager_register(
    uint8_t vector,
    interrupt_handler_t handler);

/*
 * Unregisters the handler for the given interrupt vector.
 */
void interrupt_manager_unregister(uint8_t vector);

/*
 * Dispatches the given vector to its registered handler.
 *
 * Called by the arch/x86 common interrupt entry point after the
 * CPU state has been saved.
 */
void interrupt_manager_dispatch(uint8_t vector);

#endif