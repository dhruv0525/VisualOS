/* SPDX-License-Identifier: MIT
 *
 * VisualOS - serial.h
 *
 * Purpose:
 *   Public API for the UART 16550 serial driver.
 *
 * Responsibility:
 *   Defines the serial init/write interface used for kernel
 *   diagnostics and, later, event transport to the Bridge.
 *
 * Milestone:
 *   M1 - Core Kernel Foundations
 */

#ifndef VISUALOS_SERIAL_H
#define VISUALOS_SERIAL_H

#include <stdint.h>

/*
 * Initializes the 16550-compatible UART on COM1 at 115200 baud,
 * 8 data bits, no parity, 1 stop bit (8N1), with FIFOs enabled.
 */
void serial_initialize(void);

/*
 * Writes a single character to the serial port.
 *
 * A newline is transmitted as a carriage-return/line-feed pair
 * so terminal emulators render line starts correctly.
 */
void serial_write_char(char c);

/*
 * Writes a null-terminated string to the serial port.
 */
void serial_write_string(const char* str);

/*
 * Returns non-zero when the UART transmitter holding register is empty
 * and ready to accept another byte without blocking.
 *
 * Used by the event transport to drain the ring buffer without
 * stalling from interrupt context.
 */
int serial_transmit_ready(void);

/*
 * Writes a single byte to the serial port without waiting for the
 * transmitter. The byte is only written if the transmitter is ready;
 * otherwise it is silently dropped.
 *
 * Returns 1 if the byte was transmitted, 0 if the transmitter was busy.
 */
int serial_write_byte_nonblocking(uint8_t byte);

#endif