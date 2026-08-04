/* SPDX-License-Identifier: MIT
 *
 * VisualOS - panic.h
 *
 * Purpose:
 *   Public interface for kernel panic handling.
 *
 * Responsibility:
 *   Provides the panic() entry point for unrecoverable
 *   kernel errors.
 *
 * Milestone:
 *   M1 - Core Kernel Foundations
 */

#ifndef VISUALOS_PANIC_H
#define VISUALOS_PANIC_H

/*
 * Stops kernel execution after displaying
 * a fatal error message.
 *
 * This function never returns.
 */
__attribute__((noreturn))
void panic(const char* message);

#endif