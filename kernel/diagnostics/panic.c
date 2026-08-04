/* SPDX-License-Identifier: MIT
 *
 * VisualOS - panic.c
 *
 * Purpose:
 *   Implements kernel panic handling.
 *
 * Responsibility:
 *   Displays a fatal error message and halts execution.
 *
 * Milestone:
 *   M1 - Core Kernel Foundations
 */

#include "panic.h"

#include "../drivers/vga_text.h"

void panic(const char* message)
{
    vga_initialize();

    vga_set_color(
        VGA_COLOR_WHITE,
        VGA_COLOR_RED);

    vga_write_string("========================================\n");
    vga_write_string("          VISUALOS KERNEL PANIC\n");
    vga_write_string("========================================\n\n");

    vga_set_color(
        VGA_COLOR_YELLOW,
        VGA_COLOR_BLACK);

    vga_write_string("Reason:\n");

    vga_set_color(
        VGA_COLOR_WHITE,
        VGA_COLOR_BLACK);

    vga_write_string(message);

    vga_write_string("\n\nSystem halted.");

    while (1)
    {
        __asm__ volatile (
            "cli\n\t"
            "hlt"
        );
    }
}