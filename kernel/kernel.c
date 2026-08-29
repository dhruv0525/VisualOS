/*
 * SPDX-License-Identifier: MIT
 *
 * VisualOS
 *
 * File: kernel.c
 * Purpose:
 *   Entry point of the VisualOS kernel after boot.
 *   Exercises the M1 runtime library and drivers.
 *
 * Milestone:
 *   M1
 */

#include "drivers/serial.h"
#include "drivers/vga_text.h"
#include "lib/printf.h"
#include "lib/string.h"

void kernel_main(void)
{
    char banner[24];

    vga_initialize();
    serial_initialize();

    kprintf("VisualOS boot: runtime library, printf, serial\n");

    strcpy(banner, "VisualOS");
    strcat(banner, " M1");

    kprintf("strlen(\"%s\") = %d\n", banner, (int)strlen(banner));
    kprintf("format: hex=%x signed=%d unsigned=%u char=%c\n",
            0xCAFE, -1234, 4000000000u, 'K');
    kprintf("pointer: %p\n", (const void*)0x00100020);
    kprintf("ready.\n");
}