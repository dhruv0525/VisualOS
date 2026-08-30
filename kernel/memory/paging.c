/* SPDX-License-Identifier: MIT
 *
 * VisualOS - paging.c
 *
 * Purpose:
 *   Implements paging structure manipulation.
 *
 * Responsibility:
 *   Builds and installs the kernel page directory/tables, identity-maps
 *   all usable physical memory (plus the low 1 MiB for device holes
 *   such as the VGA buffer), and enables x86 paging. Also provides
 *   per-process address spaces: a user page directory can be created
 *   by cloning the kernel mapping and switched in via CR3.
 *
 * Milestone:
 *   M3 - Memory Management
 *   M5 - System Calls and User Mode
 */

#include "paging.h"

#include <stdint.h>

#include "../lib/string.h"
#include "pmm.h"

/*
 * Active kernel page directory, allocated as an aligned frame from the
 * PMM and written to CR3 by paging_enable.
 */
static uint32_t* kernel_pd;

/*
 * The low 1 MiB is always identity-mapped so device windows (VGA text
 * buffer at 0xB8000, BIOS/ROM holes) remain addressable even though the
 * memory map lists them as non-usable.
 */
#define LOW_IDENTITY_END 0x100000u

static inline void invlpg(uint32_t addr)
{
    __asm__ volatile("invlpg (%0)" : : "r"(addr) : "memory");
}

/*
 * Ensures a page table exists in pd for pd_index.
 *
 * Flags are copied into the page directory entry so the directory
 * grants the same supervisor/user + writable permissions the page
 * table does.
 */
static int ensure_pt_on(uint32_t* pd, uint32_t pd_index, uint32_t flags)
{
    if (pd[pd_index] & PAGE_PRESENT)
    {
        return 0;
    }

    const uint32_t pt_addr = pmm_alloc_frame();

    if (pt_addr == 0u)
    {
        return 1;
    }

    memset((void*)(uintptr_t)pt_addr, 0, PAGE_SIZE);

    pd[pd_index] =
        pt_addr |
        PAGE_PRESENT |
        (flags & (PAGE_WRITABLE | PAGE_USER));

    return 0;
}

/*
 * Maps single virtual page vaddr to physical paddr inside pd.
 * paddr must be 4 KiB aligned.
 */
static int map_page_on(uint32_t* pd, uint32_t vaddr, uint32_t paddr, uint32_t flags)
{
    if (ensure_pt_on(pd, vaddr >> 22, flags) != 0)
    {
        return 1;
    }

    uint32_t* pt =
        (uint32_t*)(uintptr_t)(pd[vaddr >> 22] & PAGE_ADDR_MASK);

    pt[(vaddr >> 12) & 0x3FFu] =
        (paddr & PAGE_ADDR_MASK) | PAGE_PRESENT | flags;

    invlpg(vaddr);
    return 0;
}

void paging_initialize(void)
{
    kernel_pd = (uint32_t*)(uintptr_t)pmm_alloc_frame();

    if (kernel_pd == NULL)
    {
        return;
    }

    memset(kernel_pd, 0, PAGE_SIZE);

    extern uint8_t _kernel_end[];

    const uint32_t region_count = pmm_region_count();
    const struct pmm_region* regions = pmm_regions();

    for (uint32_t i = 0u; i < region_count; i++)
    {
        uint32_t addr = regions[i].start & ~(PAGE_SIZE - 1u);
        uint32_t end = regions[i].start + regions[i].length;

        if (end > 0xFFFFF000u)
        {
            end = 0xFFFFF000u;
        }

        end = (end + (PAGE_SIZE - 1u)) & ~(PAGE_SIZE - 1u);

        for (; addr < end; addr += PAGE_SIZE)
        {
            map_page_on(kernel_pd, addr, addr, PAGE_WRITABLE);
        }
    }

    /* Identity-map the kernel image (1 MiB to _kernel_end) so the
     * kernel's BSS and static data remain addressable after paging enable. */
    {
        uint32_t addr = (0x100000u + (PAGE_SIZE - 1u)) & ~(PAGE_SIZE - 1u);
        uint32_t end = ((uint32_t)(uintptr_t)_kernel_end + (PAGE_SIZE - 1u)) & ~(PAGE_SIZE - 1u);

        for (; addr < end; addr += PAGE_SIZE)
        {
            map_page_on(kernel_pd, addr, addr, PAGE_WRITABLE);
        }
    }

    for (uint32_t addr = 0u; addr < LOW_IDENTITY_END; addr += PAGE_SIZE)
    {
        map_page_on(kernel_pd, addr, addr, PAGE_WRITABLE);
    }
}

void paging_enable(void)
{
    const uint32_t pd_addr = (uint32_t)(uintptr_t)kernel_pd;

    __asm__ volatile(
        "mov %0, %%cr3\n\t"
        "mov %%cr0, %%eax\n\t"
        "orl $0x80000000, %%eax\n\t"
        "mov %%eax, %%cr0\n\t"
        :
        : "r"(pd_addr)
        : "eax", "memory");
}

int paging_map_page(uint32_t vaddr, uint32_t paddr, uint32_t flags)
{
    return map_page_on(kernel_pd, vaddr, paddr, flags);
}

int paging_map_page_on(uint32_t* pd, uint32_t vaddr, uint32_t paddr, uint32_t flags)
{
    if (pd == NULL)
    {
        return 1;
    }

    return map_page_on(pd, vaddr, paddr, flags);
}

/*
 * Creates a new user address space: a fresh page directory whose entries
 * clone the kernel page directory. Because the kernel lives in the
 * identity map, user page directories share the kernel's page tables, so
 * the kernel remains reachable after a CR3 switch to the user PD.
 * Returns the page directory pointer, or NULL on allocation failure.
 */
uint32_t* paging_create_address_space(void)
{
    uint32_t* pd = (uint32_t*)(uintptr_t)pmm_alloc_frame();

    if (pd == NULL)
    {
        return NULL;
    }

    /* Clone every page directory entry from the kernel PD. */
    for (uint32_t i = 0u; i < PAGE_DIRECTORY_ENTRIES; i++)
    {
        pd[i] = kernel_pd[i];
    }

    return pd;
}

/*
 * Switches the active page directory (writes CR3), flushing the TLB.
 */
void paging_switch_cr3(uint32_t* pd)
{
    const uint32_t pd_addr = (uint32_t)(uintptr_t)pd;

    __asm__ volatile("mov %0, %%cr3" : : "r"(pd_addr) : "memory");
}

/*
 * Returns the active (kernel) page directory pointer.
 */
uint32_t* paging_kernel_directory(void)
{
    return kernel_pd;
}

void paging_unmap_page(uint32_t vaddr)
{
    const uint32_t pde = kernel_pd[vaddr >> 22];

    if (!(pde & PAGE_PRESENT))
    {
        return;
    }

    uint32_t* pt =
        (uint32_t*)(uintptr_t)(pde & PAGE_ADDR_MASK);

    const uint32_t index = (vaddr >> 12) & 0x3FFu;

    if (pt[index] & PAGE_PRESENT)
    {
        pt[index] = 0u;
        invlpg(vaddr);
    }
}

uint32_t paging_translate(uint32_t vaddr)
{
    const uint32_t pde = kernel_pd[vaddr >> 22];

    if (!(pde & PAGE_PRESENT))
    {
        return 0u;
    }

    uint32_t* pt =
        (uint32_t*)(uintptr_t)(pde & PAGE_ADDR_MASK);

    const uint32_t pte = pt[(vaddr >> 12) & 0x3FFu];

    if (!(pte & PAGE_PRESENT))
    {
        return 0u;
    }

    return (pte & PAGE_ADDR_MASK) | (vaddr & (PAGE_SIZE - 1u));
}
