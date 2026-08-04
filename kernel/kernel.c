/*
 * SPDX-License-Identifier: MIT
 *
 * VisualOS
 *
 * File: kernel.c
 * Purpose:
 *   Entry point of the VisualOS kernel after boot.
 *
 * Milestone:
 *   M0-A3
 */

#include "drivers/vga_text.h"

void kernel_main(void)
{
    vga_initialize();

    vga_write_string("Hello, VisualOS!");

    while (1)
    {
        __asm__ volatile ("hlt");
    }
}