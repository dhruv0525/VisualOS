/* SPDX-License-Identifier: MIT
 *
 * VisualOS - vga_text.h
 *
 * Purpose:
 *   Public interface for the VGA text-mode console driver.
 *
 * Responsibility:
 *   Provides a simple console API for writing text to the
 *   VGA text buffer without exposing hardware details.
 *
 * Milestone:
 *   M0-A3
 */

#ifndef VISUALOS_VGA_TEXT_H
#define VISUALOS_VGA_TEXT_H

#include <stdint.h>

/*
 * Standard VGA text-mode colors.
 */
typedef enum
{
    VGA_COLOR_BLACK         = 0,
    VGA_COLOR_BLUE          = 1,
    VGA_COLOR_GREEN         = 2,
    VGA_COLOR_CYAN          = 3,
    VGA_COLOR_RED           = 4,
    VGA_COLOR_MAGENTA       = 5,
    VGA_COLOR_BROWN         = 6,
    VGA_COLOR_LIGHT_GREY    = 7,
    VGA_COLOR_DARK_GREY     = 8,
    VGA_COLOR_LIGHT_BLUE    = 9,
    VGA_COLOR_LIGHT_GREEN   = 10,
    VGA_COLOR_LIGHT_CYAN    = 11,
    VGA_COLOR_LIGHT_RED     = 12,
    VGA_COLOR_LIGHT_MAGENTA = 13,
    VGA_COLOR_YELLOW        = 14,
    VGA_COLOR_WHITE         = 15

} vga_color_t;

/*
 * Driver initialization.
 */
void vga_initialize(void);

/*
 * Clears the entire screen.
 */
void vga_clear(void);

/*
 * Sets foreground/background colors.
 */
void vga_set_color(
    vga_color_t foreground,
    vga_color_t background
);

/*
 * Writes one character.
 */
void vga_put_char(char c);

/*
 * Writes a null-terminated string.
 */
void vga_write_string(const char* str);

#endif