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

#endif