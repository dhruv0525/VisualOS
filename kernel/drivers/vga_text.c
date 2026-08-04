/* SPDX-License-Identifier: MIT
 *
 * VisualOS - vga_text.c
 *
 * Purpose:
 *   Implements the VGA text-mode console driver.
 *
 * Responsibility:
 *   Provides low-level routines for writing characters and
 *   strings to the VGA text buffer.
 *
 * Milestone:
 *   M0-A3
 */

#include "vga_text.h"

#include <stddef.h>

#define VGA_WIDTH   80
#define VGA_HEIGHT  25

static volatile uint16_t* const VGA_MEMORY =
    (volatile uint16_t*)0xB8000;

static size_t terminal_row = 0;
static size_t terminal_column = 0;

static uint8_t terminal_color = 0;

/*
 * Creates a VGA color byte.
 */
static inline uint8_t vga_entry_color(
    vga_color_t foreground,
    vga_color_t background)
{
    return (uint8_t)(foreground | (background << 4));
}

/*
 * Creates one VGA text entry.
 */
static inline uint16_t vga_entry(
    unsigned char character,
    uint8_t color)
{
    return (uint16_t)character | ((uint16_t)color << 8);
}

void vga_set_color(
    vga_color_t foreground,
    vga_color_t background)
{
    terminal_color = vga_entry_color(foreground, background);
}

void vga_clear(void)
{
    for (size_t row = 0; row < VGA_HEIGHT; ++row)
    {
        for (size_t column = 0; column < VGA_WIDTH; ++column)
        {
            const size_t index = row * VGA_WIDTH + column;

            VGA_MEMORY[index] =
                vga_entry(' ', terminal_color);
        }
    }

    terminal_row = 0;
    terminal_column = 0;
}

void vga_initialize(void)
{
    terminal_row = 0;
    terminal_column = 0;

    vga_set_color(
        VGA_COLOR_WHITE,
        VGA_COLOR_BLACK);

    vga_clear();
}

void vga_put_char(char c)
{
    if (c == '\n')
    {
        terminal_column = 0;
        terminal_row++;

        if (terminal_row >= VGA_HEIGHT)
        {
            terminal_row = 0;
        }

        return;
    }

    const size_t index =
        terminal_row * VGA_WIDTH + terminal_column;

    VGA_MEMORY[index] =
        vga_entry((unsigned char)c, terminal_color);

    terminal_column++;

    if (terminal_column >= VGA_WIDTH)
    {
        terminal_column = 0;
        terminal_row++;

        if (terminal_row >= VGA_HEIGHT)
        {
            terminal_row = 0;
        }
    }
}

void vga_write_string(const char* str)
{
    while (*str != '\0')
    {
        vga_put_char(*str);
        ++str;
    }
}