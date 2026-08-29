/* SPDX-License-Identifier: MIT
 *
 * VisualOS - isr.h
 *
 * Purpose:
 *   Declares the common x86 ISR dispatch interface.
 *
 * Responsibility:
 *   Defines the CPU register frame layout captured by the ISR
 *   stubs and the common C handler entry point.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#ifndef VISUALOS_ISR_H
#define VISUALOS_ISR_H

#include <stdint.h>

/*
 * CPU register frame captured by isr_stubs.asm and passed to
 * isr_handler. Field order matches the assembly push sequence.
 */
struct interrupt_frame
{
    uint32_t gs;
    uint32_t fs;
    uint32_t es;
    uint32_t ds;

    uint32_t eax;
    uint32_t ecx;
    uint32_t edx;
    uint32_t ebx;
    uint32_t esp;
    uint32_t ebp;
    uint32_t esi;
    uint32_t edi;

    uint32_t int_no;
    uint32_t err_code;

    uint32_t eip;
    uint32_t cs;
    uint32_t eflags;
    uint32_t user_esp;
    uint32_t user_ss;

} __attribute__((packed));

/*
 * Common C handler invoked by every ISR stub.
 *
 * CPU exceptions are escalated to the panic path; hardware IRQs
 * are dispatched through the interrupt manager and acknowledged.
 */
void isr_handler(struct interrupt_frame* frame);

#endif