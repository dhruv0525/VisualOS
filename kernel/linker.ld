/* SPDX-License-Identifier: MIT
 *
 * VisualOS
 *
 * File: linker.ld
 * Purpose:
 *   Defines the memory layout of the VisualOS kernel.
 *
 * Responsibilities:
 *   - Places the Multiboot2 header where GRUB can find it.
 *   - Defines the layout of executable and data sections.
 *   - Sets the kernel entry point.
 *
 * Milestone:
 *   M0-A2
 */

ENTRY(_start)

SECTIONS
{
    /* Load kernel at physical address 1 MiB */
    . = 1M;

    /* Physical bounds of the kernel image, used by the PMM
     * to reserve the code/data as it initializes. */
    _kernel_start = .;

    .text ALIGN(4K) :
    {
        *(.multiboot)
        *(.text*)
    }

    .rodata ALIGN(4K) :
    {
        *(.rodata*)
    }

    .data ALIGN(4K) :
    {
        *(.data*)
    }

    .bss ALIGN(4K) :
    {
        *(COMMON)
        *(.bss*)
    }

    _kernel_end = .;
}