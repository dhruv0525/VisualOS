/* SPDX-License-Identifier: MIT
 *
 * VisualOS - paging.h
 *
 * Purpose:
 *   Declares paging structures and control API.
 *
 * Responsibility:
 *   Defines page directory/table entry layout and manipulation,
 *   identity-maps all usable physical memory, and enables paging.
 *
 * Milestone:
 *   M3 - Memory Management
 *   M5 - System Calls and User Mode
 */

#ifndef VISUALOS_PAGING_H
#define VISUALOS_PAGING_H

#include <stdint.h>

/*
 * x86 page size.
 */
#define PAGE_SIZE 4096u

/*
 * Page directory/table entries, indexed by translation path.
 */
#define PAGE_DIRECTORY_ENTRIES 1024u
#define PAGE_TABLE_ENTRIES     1024u

/*
 * Page entry flags (x86 PTE/PDE bit layout).
 */
#define PAGE_PRESENT   (1u << 0)
#define PAGE_WRITABLE  (1u << 1)
#define PAGE_USER      (1u << 2)
#define PAGE_ACCESSED  (1u << 5)
#define PAGE_DIRTY     (1u << 6)

/*
 * Mask isolating the physical frame address inside a PTE/PDE.
 */
#define PAGE_ADDR_MASK 0xFFFFF000u

/*
 * Builds the initial page directory: identity-maps every page in each
 * recorded usable region of physical memory plus the low 1 MiB
 * (covering the VGA region and other non-mapped device holes), with
 * 4 KiB pages.
 *
 * Must be called after the PMM is initialized and before
 * paging_enable. All frames stay pinned: the kernel's identity
 * mapping intentionally covers every usable frame.
 */
void paging_initialize(void);

/*
 * Installs the active page directory and enables paging
 * (CR3 + CR0.PG).
 */
void paging_enable(void);

/*
 * Maps virtual address vaddr to physical address paddr with the given
 * flags, allocating a page table if needed.
 *
 * Returns 0 on success, or 1 if a page table frame could not be
 * allocated.
 */
int paging_map_page(uint32_t vaddr, uint32_t paddr, uint32_t flags);

/*
 * Unmaps the page containing vaddr (if present) and flushes the TLB.
 */
void paging_unmap_page(uint32_t vaddr);

/*
 * Maps virtual address vaddr to physical address paddr with the given
 * flags, allocating a page table if needed, inside an arbitrary page
 * directory (for per-process address spaces).
 *
 * Returns 0 on success, or 1 if a page table frame could not be
 * allocated.
 */
int paging_map_page_on(uint32_t* pd, uint32_t vaddr, uint32_t paddr, uint32_t flags);

/*
 * Creates a new address space: a fresh page directory cloning the
 * kernel's page directory (sharing the kernel page tables), into which
 * user pages can be mapped. Returns the page directory pointer, or NULL
 * if a frame could not be allocated.
 */
uint32_t* paging_create_address_space(void);

/*
 * Switches the active page directory to pd (writes CR3).
 */
void paging_switch_cr3(uint32_t* pd);

/*
 * Returns the active kernel page directory pointer.
 */
uint32_t* paging_kernel_directory(void);

/*
 * Returns the physical address mapped at vaddr, or 0 if the page is
 * not present.
 */
uint32_t paging_translate(uint32_t vaddr);

#endif