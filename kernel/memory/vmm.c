/* SPDX-License-Identifier: MIT
 *
 * VisualOS - vmm.c
 *
 * Purpose:
 *   Implements virtual memory management.
 *
 * Responsibility:
 *   Coordinates page directory/table state per address space through
 *   the paging layer, allocating physical frames for anonymous regions.
 *
 * Milestone:
 *   M3 - Memory Management
 */

#include "vmm.h"

#include <stdint.h>

#include "paging.h"
#include "pmm.h"

int vmm_map_region(
    uint32_t vaddr,
    uint32_t paddr,
    uint32_t length,
    uint32_t flags)
{
    uint32_t v = vaddr;

    for (; v < vaddr + length; v += PAGE_SIZE)
    {
        const uint32_t p = paddr + (v - vaddr);

        if (paging_map_page(v, p, flags) != 0)
        {
            return -1;
        }
    }

    return 0;
}

int vmm_map_anon_region(
    uint32_t vaddr,
    uint32_t length,
    uint32_t flags)
{
    uint32_t mapped = 0u;

    for (uint32_t v = vaddr; v < vaddr + length; v += PAGE_SIZE)
    {
        const uint32_t frame = pmm_alloc_frame();

        if (frame == 0u)
        {
            vmm_unmap_region(vaddr, mapped);
            return -1;
        }

        if (paging_map_page(v, frame, flags) != 0)
        {
            pmm_free_frame(frame);
            vmm_unmap_region(vaddr, mapped);
            return -1;
        }

        mapped += PAGE_SIZE;
    }

    return 0;
}

int vmm_unmap_region(uint32_t vaddr, uint32_t length)
{
    for (uint32_t v = vaddr; v < vaddr + length; v += PAGE_SIZE)
    {
        paging_unmap_page(v);
    }

    return 0;
}

uint32_t vmm_get_mapping(uint32_t vaddr)
{
    return paging_translate(vaddr);
}