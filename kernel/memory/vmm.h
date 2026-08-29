/* SPDX-License-Identifier: MIT
 *
 * VisualOS - vmm.h
 *
 * Purpose:
 *   Declares the virtual memory manager API.
 *
 * Responsibility:
 *   Defines the address space mapping interface built on the paging
 *   layer and backed by physical frames from the PMM.
 *
 * Milestone:
 *   M3 - Memory Management
 */

#ifndef VISUALOS_VMM_H
#define VISUALOS_VMM_H

#include <stdint.h>

/*
 * Mapping flag bits. Bit positions mirror the x86 page entry layout so
 * they pass straight through to paging. The present bit is applied
 * automatically by the paging layer.
 */
#define VMM_PAGE_WRITABLE (1u << 1)
#define VMM_PAGE_USER     (1u << 2)

/*
 * Maps an already-allocated range of physical frames at virtual range
 * [vaddr, vaddr + length).
 *
 * vaddr and paddr must be 4 KiB aligned, length a multiple of 4 KiB.
 * Returns 0 on success, -1 if a page table could not be allocated.
 */
int vmm_map_region(
    uint32_t vaddr,
    uint32_t paddr,
    uint32_t length,
    uint32_t flags);

/*
 * Allocates fresh physical frames from the PMM and maps them at
 * virtual range [vaddr, vaddr + length).
 *
 * vaddr must be 4 KiB aligned, length a multiple of 4 KiB.
 * Returns 0 on success, -1 if any frame could not be allocated
 * (already-mapped pages are unmapped before returning).
 */
int vmm_map_anon_region(
    uint32_t vaddr,
    uint32_t length,
    uint32_t flags);

/*
 * Unmaps the virtual range [vaddr, vaddr + length).
 * Returns 0.
 */
int vmm_unmap_region(uint32_t vaddr, uint32_t length);

/*
 * Returns the physical address backing vaddr, or 0 if the page is not
 * present.
 */
uint32_t vmm_get_mapping(uint32_t vaddr);

#endif