/* SPDX-License-Identifier: MIT
 *
 * VisualOS - user/user.ld
 *
 * Purpose:
 *   Linker script for the freestanding ring-3 user program.
 *
 * Responsibility:
 *   Places the user program at a virtual address above the kernel's
 *   identity map (0x40000000) so it does not collide with kernel or
 *   physical-RAM mappings in the process page directory.
 */

ENTRY(_start)

SECTIONS
{
    . = 0x40000000;

    .text ALIGN(4K) :
    {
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
}
