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
#include "diagnostics/panic.h"
void kernel_main(void)
{
    panic("Testing panic subsystem.");
}