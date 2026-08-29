/* SPDX-License-Identifier: MIT
 *
 * VisualOS - page_fault.h
 *
 * Purpose:
 *   Declares the page fault handler API.
 *
 * Responsibility:
 *   Defines the ISR14 entry point that decodes CR2 and the error code
 *   into a diagnostic before panicking.
 *
 * Milestone:
 *   M3 - Memory Management
 */

#ifndef VISUALOS_PAGE_FAULT_H
#define VISUALOS_PAGE_FAULT_H

/*
 * Opaque machine-level interrupt frame carried by every ISR.
 * The full definition lives in arch/x86/isr.h.
 */
struct interrupt_frame;

/*
 * Handler for CPU exception 14 (page fault).
 *
 * Decodes the faulting address (CR2) and the error code, prints a
 * diagnostic, and panics. This function never returns.
 *
 * The interrupt frame keeps the arch/x86 register layout out of the
 * public API; the definition lives in arch/x86/isr.h.
 */
__attribute__((noreturn))
void page_fault_handle(struct interrupt_frame* frame);

#endif