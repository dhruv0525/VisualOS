/* SPDX-License-Identifier: MIT
 *
 * VisualOS - io.h
 *
 * Purpose:
 *   Public API for low-level x86 port I/O.
 *
 * Responsibility:
 *   Provides inb/outb/inw/outw primitives and an I/O delay
 *   used by the PIC and timer drivers.
 *
 * Milestone:
 *   M2 - Interrupts and Timer
 */

#ifndef VISUALOS_IO_H
#define VISUALOS_IO_H

#include <stdint.h>

/*
 * Writes one byte to the given port.
 */
static inline void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile(
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
        : "memory");
}

/*
 * Reads one byte from the given port.
 */
static inline uint8_t inb(uint16_t port)
{
    uint8_t result;

    __asm__ volatile(
        "inb %1, %0"
        : "=a"(result)
        : "Nd"(port)
        : "memory");

    return result;
}

/*
 * Writes one word (16 bits) to the given port.
 */
static inline void outw(uint16_t port, uint16_t value)
{
    __asm__ volatile(
        "outw %0, %1"
        :
        : "a"(value), "Nd"(port)
        : "memory");
}

/*
 * Reads one word (16 bits) from the given port.
 */
static inline uint16_t inw(uint16_t port)
{
    uint16_t result;

    __asm__ volatile(
        "inw %1, %0"
        : "=a"(result)
        : "Nd"(port)
        : "memory");

    return result;
}

/*
 * Performs a short I/O delay by writing to the unused
 * port 0x80, required after some port writes on the PIC.
 */
static inline void io_wait(void)
{
    outb(0x80, 0);
}

#endif