/* SPDX-License-Identifier: MIT
 *
 * VisualOS - printf.h
 *
 * Purpose:
 *   Public API for the kernel formatting facility.
 *
 * Responsibility:
 *   Declares kprintf(), which emits formatted output to the
 *   console and serial drivers.
 *
 * Milestone:
 *   M1 - Core Kernel Foundations
 */

#ifndef VISUALOS_PRINTF_H
#define VISUALOS_PRINTF_H

/*
 * Formats and prints a message to the VGA console and serial port.
 *
 * Supported conversions:
 *   %c  character
 *   %s  null-terminated string
 *   %d  signed decimal integer
 *   %i  signed decimal integer
 *   %u  unsigned decimal integer
 *   %x  unsigned hexadecimal (lowercase)
 *   %X  unsigned hexadecimal (uppercase)
 *   %p  pointer (0x-prefixed hexadecimal)
 *   %%  literal percent sign
 *
 * Unsupported conversion specifiers are printed verbatim.
 */
void kprintf(const char* fmt, ...);

#endif