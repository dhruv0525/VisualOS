/* SPDX-License-Identifier: MIT
 *
 * VisualOS - pmm.h
 *
 * Purpose:
 *   Declares the physical memory manager API.
 *
 * Responsibility:
 *   Defines frame allocation/free interface over a bitmap of the
 *   machine's physical RAM, seeded from the Multiboot2 memory map.
 *
 * Milestone:
 *   M3 - Memory Management
 */

#ifndef VISUALOS_PMM_H
#define VISUALOS_PMM_H

#include <stdint.h>

/*
 * Size in bytes of a single physical memory frame/page.
 */
#define PMM_FRAME_SIZE 4096u

/*
 * A contiguous usable region of physical memory.
 */
struct pmm_region
{
    uint32_t start;
    uint32_t length;
};

/*
 * Parses the Multiboot2 boot info structure, marks every usable
 * region free in the frame bitmap, then reserves low memory,
 * the kernel image, and the boot info structure itself.
 *
 *   mbi_addr     - physical address of the Multiboot2 info tag list
 *   kernel_start - first byte of the loaded kernel image
 *   kernel_end   - one past the last byte of the kernel image
 *
 * Passed kernel bounds keep this module free of linker-symbol
 * dependencies so it remains host-compilable for unit tests.
 */
void pmm_initialize_from_multiboot(
    uint32_t mbi_addr,
    uint32_t kernel_start,
    uint32_t kernel_end);

/*
 * Adds a contiguous range [start, start + size) of physical
 * addresses to the free frame pool.
 *
 * Used directly by host unit tests and internally by
 * pmm_initialize_from_multiboot for each usable memory map entry.
 */
void pmm_initialize_region(uint32_t start, uint32_t size);

/*
 * Marks the frame containing the given physical address as used.
 */
void pmm_reserve_frame(uint32_t address);

/*
 * Marks every frame in [start, end) as used.
 */
void pmm_reserve_address_range(uint32_t start, uint32_t end);

/*
 * Allocates one frame.
 *
 * Returns the physical address of the frame, or 0 on exhaustion.
 * Address 0 is permanently reserved so it can serve as the failure
 * sentinel.
 */
uint32_t pmm_alloc_frame(void);

/*
 * Releases one frame allocated by pmm_alloc_frame.
 *
 * Double-freeing and freeing an already-free frame are ignored.
 */
void pmm_free_frame(uint32_t address);

/*
 * Returns the total number of usable frames discovered.
 */
uint32_t pmm_total_frames(void);

/*
 * Returns the number of currently free frames.
 */
uint32_t pmm_free_frames(void);

/*
 * Returns the number of currently allocated (used) frames.
 */
uint32_t pmm_used_frames(void);

/*
 * Returns the total size in bytes of usable RAM discovered.
 */
uint32_t pmm_memory_size(void);

/*
 * Returns the number of recorded usable regions.
 */
uint32_t pmm_region_count(void);

/*
 * Returns the recorded usable regions the paging layer identity-maps.
 */
const struct pmm_region* pmm_regions(void);

#endif