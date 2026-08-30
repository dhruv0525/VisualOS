/* SPDX-License-Identifier: MIT
 *
 * VisualOS - elf_loader.h
 *
 * Purpose:
 *   Declares the user program loader API.
 *
 * Responsibility:
 *   Maps the segments of an ELF user binary into a fresh per-process
 *   address space and prepares the user entry point and stack.
 *
 * Milestone:
 *   M5 - System Calls and User Mode
 */

#ifndef VISUALOS_ELF_LOADER_H
#define VISUALOS_ELF_LOADER_H

#include <stdint.h>
#include <stddef.h>

/*
 * Result of loading a user program: the new address space and the
 * user-mode entry state to hand to process_create_user.
 */
struct elf_load_result
{
    /* New per-process page directory (a fresh user address space). */
    uint32_t* page_directory;

    /* Virtual entry point of the user program (ELF e_entry). */
    uint32_t entry;

    /* Top of the freshly allocated user stack. */
    uint32_t user_stack_top;
};

/*
 * Loads the 32-bit ELF image at `elf` (of `size` bytes) into a new
 * per-process address space: creates the page directory, maps each
 * PT_LOAD segment at its virtual address, maps the low user stack, and
 * returns the loaded address space and entry point in `out`.
 *
 * Returns 0 on success, or -1 on failure.
 */
int elf_load_user_process(
    const void* elf,
    size_t size,
    struct elf_load_result* out);

#endif
