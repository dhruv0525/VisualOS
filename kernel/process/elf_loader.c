/* SPDX-License-Identifier: MIT
 *
 * VisualOS - elf_loader.c
 *
 * Purpose:
 *   Implements user program loading.
 *
 * Responsibility:
 *   Parses a 32-bit ELF user binary and maps its segments plus a user
 *   stack into a process's address space.
 *
 * Milestone:
 *   M5 - System Calls and User Mode
 */

#include "elf_loader.h"

#include <stdint.h>
#include <stddef.h>

#include "../lib/string.h"
#include "../memory/paging.h"
#include "../memory/pmm.h"

/*
 * 32-bit ELF identification values.
 */
#define ELF_MAGIC      0x464C457Fu    /* "\x7FELF" little-endian */
#define ELF_ET_EXEC    2u
#define ELF_EM_386     3u

/*
 * Program header types.
 */
#define PT_LOAD 1u

/*
 * User stack placement. Chosen in a high virtual region that is not
 * identity-mapped (the kernel identity map only covers physical RAM),
 * so it does not collide with kernel or heap mappings.
 */
#define ELF_USER_STACK_TOP    0xB0000000u
#define ELF_USER_STACK_PAGES  8u

/*
 * 32-bit ELF header (52 bytes).
 */
struct elf32_ehdr
{
    uint32_t magic;
    uint8_t  elf_class;
    uint8_t  elf_data;
    uint8_t  elf_version;
    uint8_t  osabi;
    uint8_t  abi_version;
    uint8_t  pad[7];
    uint16_t type;
    uint16_t machine;
    uint32_t version;
    uint32_t entry;
    uint32_t phoff;
    uint32_t shoff;
    uint32_t flags;
    uint16_t ehsize;
    uint16_t phentsize;
    uint16_t phnum;
    uint16_t shentsize;
    uint16_t shnum;
    uint16_t shstrndx;

} __attribute__((packed));

/*
 * 32-bit ELF program header (32 bytes).
 */
struct elf32_phdr
{
    uint32_t type;
    uint32_t offset;
    uint32_t vaddr;
    uint32_t paddr;
    uint32_t filesz;
    uint32_t memsz;
    uint32_t flags;
    uint32_t align;

} __attribute__((packed));

/*
 * Maps one page-aligned PT_LOAD segment [vaddr, vaddr+memsz) into pd.
 * File bytes come from the image at offset; the BSS tail is zeroed.
 * Returns 0 on success, -1 on failure.
 */
static int load_segment(
    uint32_t* pd,
    const uint8_t* image,
    const struct elf32_phdr* ph)
{
    const uint32_t vaddr   = ph->vaddr;
    const uint32_t filesz  = ph->filesz;
    const uint32_t memsz   = ph->memsz;
    const uint32_t offset  = ph->offset;

    const uint32_t load_start = vaddr & ~(PAGE_SIZE - 1u);
    const uint32_t load_end   = (vaddr + memsz + (PAGE_SIZE - 1u)) & ~(PAGE_SIZE - 1u);
    const uint32_t n_pages    = (load_end - load_start) / PAGE_SIZE;

    uint32_t phys_pages[64];

    if (n_pages > 64u)
    {
        return -1;
    }

    for (uint32_t k = 0u; k < n_pages; k++)
    {
        const uint32_t phys = pmm_alloc_frame();

        if (phys == 0u)
        {
            return -1;
        }

        memset((void*)(uintptr_t)phys, 0, PAGE_SIZE);

        if (paging_map_page_on(
                pd,
                load_start + (k * PAGE_SIZE),
                phys,
                PAGE_USER | PAGE_WRITABLE) != 0)
        {
            return -1;
        }

        phys_pages[k] = phys;
    }

    for (uint32_t i = 0u; i < filesz; i++)
    {
        const uint32_t byte_va = vaddr + i;
        const uint32_t idx     = (byte_va - load_start) / PAGE_SIZE;
        const uint32_t in_page = byte_va & (PAGE_SIZE - 1u);

        ((uint8_t*)(uintptr_t)phys_pages[idx])[in_page] = image[offset + i];
    }

    return 0;
}

int elf_load_user_process(
    const void* elf,
    size_t size,
    struct elf_load_result* out)
{
    if (elf == NULL || out == NULL || size < sizeof(struct elf32_ehdr))
    {
        return -1;
    }

    const struct elf32_ehdr* ehdr = (const struct elf32_ehdr*)elf;

    if (ehdr->magic != ELF_MAGIC ||
        ehdr->type != ELF_ET_EXEC ||
        ehdr->machine != ELF_EM_386)
    {
        return -1;
    }

    uint32_t* pd = paging_create_address_space();

    if (pd == NULL)
    {
        return -1;
    }

    if (ehdr->phoff + ((uint32_t)ehdr->phnum * (uint32_t)ehdr->phentsize) > size)
    {
        return -1;
    }

    const uint8_t* image = (const uint8_t*)elf;

    for (uint32_t i = 0u; i < ehdr->phnum; i++)
    {
        const struct elf32_phdr* ph =
            (const struct elf32_phdr*)(const void*)(image + ehdr->phoff +
                                                    (i * ehdr->phentsize));

        if (ph->type == PT_LOAD)
        {
            if (load_segment(pd, image, ph) != 0)
            {
                return -1;
            }
        }
    }

    /* Map the user stack just below ELF_USER_STACK_TOP. */
    for (uint32_t k = 0u; k < ELF_USER_STACK_PAGES; k++)
    {
        const uint32_t phys = pmm_alloc_frame();

        if (phys == 0u)
        {
            return -1;
        }

        memset((void*)(uintptr_t)phys, 0, PAGE_SIZE);

        if (paging_map_page_on(
                pd,
                ELF_USER_STACK_TOP - ((k + 1u) * PAGE_SIZE),
                phys,
                PAGE_USER | PAGE_WRITABLE) != 0)
        {
            return -1;
        }
    }

    out->page_directory = pd;
    out->entry = ehdr->entry;
    out->user_stack_top = ELF_USER_STACK_TOP;

    return 0;
}
