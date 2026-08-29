/* SPDX-License-Identifier: MIT
 *
 * VisualOS - printf.c
 *
 * Purpose:
 *   Implements the minimal kernel printf.
 *
 * Responsibility:
 *   Provides %d/%x/%s/%c formatting for kernel diagnostics,
 *   routed to both the VGA console and the serial port.
 *
 * Milestone:
 *   M1 - Core Kernel Foundations
 */

#include "printf.h"

#include <stdarg.h>
#include <stdint.h>

#include "../drivers/serial.h"
#include "../drivers/vga_text.h"
#include "string.h"

static const char* const DIGITS_LOWER = "0123456789abcdef";
static const char* const DIGITS_UPPER = "0123456789ABCDEF";

/*
 * Emits one character to every configured output sink.
 */
static void kputc(char c)
{
    vga_put_char(c);
    serial_write_char(c);
}

/*
 * Writes a null-terminated string through the output sink.
 */
static void kputs(const char* s)
{
    while (*s != '\0')
    {
        kputc(*s);
        s++;
    }
}

/*
 * Writes an unsigned value in the given base.
 */
static void kput_unsigned(
    unsigned long value,
    unsigned int base,
    const char* digits)
{
    char buffer[32];
    int index = 0;

    do
    {
        buffer[index] = digits[value % base];
        value /= base;
        index++;
    }
    while (value != 0);

    while (index > 0)
    {
        index--;
        kputc(buffer[index]);
    }
}

void kprintf(const char* fmt, ...)
{
    va_list args;

    va_start(args, fmt);

    while (*fmt != '\0')
    {
        if (*fmt != '%')
        {
            kputc(*fmt);
            fmt++;
            continue;
        }

        fmt++;

        switch (*fmt)
        {
            case 'c':
            {
                const char c = (char)va_arg(args, int);

                kputc(c);
                break;
            }

            case 's':
            {
                const char* s = va_arg(args, const char*);

                if (s == NULL)
                {
                    s = "(null)";
                }

                kputs(s);
                break;
            }

            case 'd':
            case 'i':
            {
                const int value = va_arg(args, int);
                unsigned int magnitude;

                if (value < 0)
                {
                    kputc('-');
                    magnitude = (unsigned int)(-(value + 1)) + 1u;
                }
                else
                {
                    magnitude = (unsigned int)value;
                }

                kput_unsigned(magnitude, 10, DIGITS_LOWER);
                break;
            }

            case 'u':
            {
                const unsigned int value = va_arg(args, unsigned int);

                kput_unsigned(value, 10, DIGITS_LOWER);
                break;
            }

            case 'x':
            {
                const unsigned int value = va_arg(args, unsigned int);

                kput_unsigned(value, 16, DIGITS_LOWER);
                break;
            }

            case 'X':
            {
                const unsigned int value = va_arg(args, unsigned int);

                kput_unsigned(value, 16, DIGITS_UPPER);
                break;
            }

            case 'p':
            {
                const void* pointer = va_arg(args, const void*);

                kputs("0x");
                kput_unsigned((unsigned long)(uintptr_t)pointer, 16, DIGITS_LOWER);
                break;
            }

            case '%':
            {
                kputc('%');
                break;
            }

            default:
            {
                kputc('%');

                if (*fmt != '\0')
                {
                    kputc(*fmt);
                }

                break;
            }
        }

        if (*fmt != '\0')
        {
            fmt++;
        }
    }

    va_end(args);
}