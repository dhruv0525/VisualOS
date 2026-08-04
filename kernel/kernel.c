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
 *   M0-A2
 */

#include <stdint.h>

/* VGA text buffer starts at physical address 0xB8000 */
static volatile uint16_t* const VGA_BUFFER = (uint16_t*)0xB8000;

static const uint8_t VGA_COLOR = 0x0F; /* White on black */

void kernel_main(void)
{
    const char* message = "Hello, VisualOS!";

    for (uint32_t i = 0; message[i] != '\0'; ++i)
    {
        VGA_BUFFER[i] = ((uint16_t)VGA_COLOR << 8) | message[i];
    }

    while (1)
    {
        __asm__ volatile ("hlt");
    }
}