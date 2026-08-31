/* SPDX-License-Identifier: MIT
 *
 * VisualOS - serial.c
 *
 * Purpose:
 *   Implements the UART 16550 serial driver.
 *
 * Responsibility:
 *   Initializes COM1 and writes bytes for host-side consumption.
 *
 * Milestone:
 *   M1 - Core Kernel Foundations
 */

#include "serial.h"

#include <stdint.h>

/*
 * COM1 base port.
 */
#define SERIAL_COM1_BASE 0x3F8

#define SERIAL_DATA_PORT       (SERIAL_COM1_BASE + 0)
#define SERIAL_INTERRUPT_PORT  (SERIAL_COM1_BASE + 1)
#define SERIAL_FIFO_PORT       (SERIAL_COM1_BASE + 2)
#define SERIAL_LINE_PORT       (SERIAL_COM1_BASE + 3)
#define SERIAL_MODEM_PORT      (SERIAL_COM1_BASE + 4)
#define SERIAL_LINE_STATUS     (SERIAL_COM1_BASE + 5)

/*
 * Baud rate divisor for 115200 baud on a 1.8432 MHz UART clock.
 */
#define SERIAL_BAUD_DIVISOR 1

#define SERIAL_LCR_DLAB       0x80
#define SERIAL_LCR_EIGHT_N_1  0x03

#define SERIAL_FCR_CLEAR      0xC7

#define SERIAL_MODEM_DTR_RTS  0x03

#define SERIAL_LSR_THR_EMPTY  0x20

/*
 * Emits one byte to the given I/O port.
 */
static inline void serial_outb(uint16_t port, uint8_t value)
{
    __asm__ volatile(
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
        : "memory");
}

/*
 * Reads one byte from the given I/O port.
 */
static inline uint8_t serial_inb(uint16_t port)
{
    uint8_t result;

    __asm__ volatile(
        "inb %1, %0"
        : "=a"(result)
        : "Nd"(port)
        : "memory");

    return result;
}

void serial_initialize(void)
{
    serial_outb(SERIAL_INTERRUPT_PORT, 0x00);
    serial_outb(SERIAL_LINE_PORT, SERIAL_LCR_DLAB);
    serial_outb(SERIAL_DATA_PORT, SERIAL_BAUD_DIVISOR & 0xFF);
    serial_outb(SERIAL_INTERRUPT_PORT, (SERIAL_BAUD_DIVISOR >> 8) & 0xFF);
    serial_outb(SERIAL_LINE_PORT, SERIAL_LCR_EIGHT_N_1);
    serial_outb(SERIAL_FIFO_PORT, SERIAL_FCR_CLEAR);
    serial_outb(SERIAL_MODEM_PORT, SERIAL_MODEM_DTR_RTS);
}

void serial_write_char(char c)
{
    while ((serial_inb(SERIAL_LINE_STATUS) & SERIAL_LSR_THR_EMPTY) == 0)
    {
    }

    if (c == '\n')
    {
        serial_outb(SERIAL_DATA_PORT, '\r');
    }

    serial_outb(SERIAL_DATA_PORT, (uint8_t)c);
}

void serial_write_string(const char* str)
{
    while (*str != '\0')
    {
        serial_write_char(*str);
        str++;
    }
}

int serial_transmit_ready(void)
{
    return (serial_inb(SERIAL_LINE_STATUS) & SERIAL_LSR_THR_EMPTY) != 0;
}

int serial_write_byte_nonblocking(uint8_t byte)
{
    if (!serial_transmit_ready())
    {
        return 0;
    }

    serial_outb(SERIAL_DATA_PORT, byte);
    return 1;
}