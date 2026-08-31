/* SPDX-License-Identifier: MIT
 *
 * VisualOS - pmm.c
 *
 * Purpose:
 *   Implements the physical frame allocator.
 *
 * Responsibility:
 *   Tracks free/used physical frames via a bitmap. Usable regions are
 *   discovered by walking the Multiboot2 memory map; low memory, the
 *   kernel image, and the boot info structure are then reserved.
 *
 * Milestone:
 *   M3 - Memory Management
 */

#include "pmm.h"

#include <stddef.h>

#include "../events/event_emit.h"
#include "../lib/string.h"

/*
 * Weak storage so this module links in host-only builds (kernel/tests)
 * without the events subsystem; the kernel's strong definition in
 * event_emit.c overrides it and event_sink is bound to emit_event.
 */
__attribute__((weak)) event_sink_fn event_sink = NULL;

/*
 * A 128 KiB bitmap tracks one frame per bit, covering 4 GiB of
 * physical memory (2^20 frames). Bit set = used, bit clear = free.
 */
#define PMM_BITMAP_BYTES (128u * 1024u)
#define PMM_MAX_FRAMES   (PMM_BITMAP_BYTES * 8u)
#define PMM_PAGE_MASK    (PMM_FRAME_SIZE - 1u)

#define PMM_MAX_REGIONS 32u

/*
 * Minimal Multiboot2 structure layout needed to find the memory map.
 * Structures beyond these fields are ignored.
 */
struct multiboot_info
{
    uint32_t total_size;
    uint32_t reserved;
};

struct multiboot_tag
{
    uint32_t type;
    uint32_t size;
};

struct multiboot_tag_mmap
{
    uint32_t type;
    uint32_t size;
    uint32_t entry_size;
    uint32_t entry_version;
};

struct multiboot_mmap_entry
{
    uint64_t addr;
    uint64_t len;
    uint32_t type;
    uint32_t zero;
};

#define MULTIBOOT_TAG_TYPE_END    0u
#define MULTIBOOT_TAG_TYPE_MMAP   6u
#define MULTIBOOT_MEMORY_AVAILABLE 1u

static uint8_t pmm_pool[PMM_BITMAP_BYTES];
static struct pmm_region pmm_regions_arr[PMM_MAX_REGIONS];
static uint32_t pmm_region_count_val;

static uint32_t pmm_total;
static uint32_t pmm_free;
static uint32_t pmm_mem_bytes;
static uint32_t pmm_next_search;
static int pmm_initialized;

/*
 * Highest physical frame index that has ever been free. Free frames can
 * only exist at indices <= this water mark, so it bounds the first-fit
 * search without tracking the shape of the bitmap.
 */
static uint32_t pmm_search_end;

static int bitmap_get(uint32_t frame)
{
    return (pmm_pool[frame >> 3] >> (frame & 7u)) & 1u;
}

static void bitmap_set(uint32_t frame)
{
    pmm_pool[frame >> 3] |= (uint8_t)(1u << (frame & 7u));
}

static void bitmap_clear(uint32_t frame)
{
    pmm_pool[frame >> 3] &= (uint8_t)~(1u << (frame & 7u));
}

static void record_region(uint32_t start, uint32_t length)
{
    if (pmm_region_count_val == 0u)
    {
        pmm_regions_arr[0].start = start;
        pmm_regions_arr[0].length = length;
        pmm_region_count_val = 1u;
        return;
    }

    struct pmm_region* prev = &pmm_regions_arr[pmm_region_count_val - 1u];

    /* Coalesce with the previous region when contiguous. */
    if (prev->start + prev->length == start)
    {
        prev->length += length;
        return;
    }

    if (pmm_region_count_val < PMM_MAX_REGIONS)
    {
        pmm_regions_arr[pmm_region_count_val].start = start;
        pmm_regions_arr[pmm_region_count_val].length = length;
        pmm_region_count_val++;
    }
}

void pmm_initialize_region(uint32_t start, uint32_t size)
{
    if (!pmm_initialized)
    {
        memset(pmm_pool, 0xFF, PMM_BITMAP_BYTES);
        pmm_total = 0u;
        pmm_free = 0u;
        pmm_mem_bytes = 0u;
        pmm_next_search = 0u;
        pmm_search_end = 0u;
        pmm_region_count_val = 0u;
        pmm_initialized = 1;
    }

    if (size == 0u)
    {
        return;
    }

    const uint32_t end = start + size;
    const uint32_t first = start & ~PMM_PAGE_MASK;
    const uint32_t last = (end + PMM_PAGE_MASK) & ~PMM_PAGE_MASK;

    if (last > first)
    {
        record_region(first, last - first);
    }

    uint32_t added = 0u;
    uint32_t frame = first / PMM_FRAME_SIZE;
    const uint32_t frame_end = last / PMM_FRAME_SIZE;

    for (; frame < frame_end; frame++)
    {
        if (frame >= PMM_MAX_FRAMES)
        {
            break;
        }

        if (!bitmap_get(frame))
        {
            continue;
        }

        bitmap_clear(frame);
        added++;

        if (frame > pmm_search_end)
        {
            pmm_search_end = frame;
        }
    }

    pmm_total += added;
    pmm_free += added;
    pmm_mem_bytes += size;
}

void pmm_reserve_frame(uint32_t address)
{
    const uint32_t frame = address / PMM_FRAME_SIZE;

    if (frame >= PMM_MAX_FRAMES || bitmap_get(frame))
    {
        return;
    }

    bitmap_set(frame);

    if (pmm_free > 0u)
    {
        pmm_free--;
    }
}

void pmm_reserve_address_range(uint32_t start, uint32_t end)
{
    if (end <= start)
    {
        return;
    }

    uint32_t frame = (start & ~PMM_PAGE_MASK) / PMM_FRAME_SIZE;
    const uint32_t frame_end =
        ((end + PMM_PAGE_MASK) & ~PMM_PAGE_MASK) / PMM_FRAME_SIZE;

    for (; frame < frame_end; frame++)
    {
        pmm_reserve_frame(frame * PMM_FRAME_SIZE);
    }
}

void pmm_initialize_from_multiboot(
    uint32_t mbi_addr,
    uint32_t kernel_start,
    uint32_t kernel_end)
{
    memset(pmm_pool, 0xFF, PMM_BITMAP_BYTES);
    pmm_total = 0u;
    pmm_free = 0u;
    pmm_mem_bytes = 0u;
    pmm_next_search = 0u;
    pmm_search_end = 0u;
    pmm_region_count_val = 0u;
    pmm_initialized = 1;

    if (mbi_addr != 0u)
    {
        const struct multiboot_info* mbi =
            (const struct multiboot_info*)(uintptr_t)mbi_addr;

        uint32_t mbi_size = mbi->total_size;

        if (mbi_size < 16u || mbi_size > 0x10000u)
        {
            mbi_size = 0x1000u;
        }

        uint32_t offset = 8u; /* skip total_size + reserved */

        while (offset + sizeof(struct multiboot_tag) <= mbi_size)
        {
            const struct multiboot_tag* tag =
                (const struct multiboot_tag*)(uintptr_t)(mbi_addr + offset);

            if (tag->type == MULTIBOOT_TAG_TYPE_END)
            {
                break;
            }

            if (tag->type == MULTIBOOT_TAG_TYPE_MMAP &&
                tag->size >= sizeof(struct multiboot_tag_mmap))
            {
                const struct multiboot_tag_mmap* mmap =
                    (const struct multiboot_tag_mmap*)tag;

                const uint8_t* entries =
                    (const uint8_t*)tag + sizeof(struct multiboot_tag_mmap);
                const uint8_t* entries_end =
                    (const uint8_t*)tag + tag->size;

                const uint8_t* entry = entries;

                while (entry + mmap->entry_size <= entries_end)
                {
                    const struct multiboot_mmap_entry* e =
                        (const struct multiboot_mmap_entry*)entry;

                    if (e->type == MULTIBOOT_MEMORY_AVAILABLE)
                    {
                        uint32_t addr = (uint32_t)e->addr;
                        uint32_t len = (uint32_t)e->len;

                        /* Clamp entries that extend past 4 GiB. */
                        if ((uint64_t)e->addr + e->len > 0xFFFFFFFFull)
                        {
                            len = (uint32_t)(0xFFFFFFFFull - e->addr);
                        }

                        if (len != 0u)
                        {
                            pmm_initialize_region(addr, len);
                        }
                    }

                    entry += mmap->entry_size;
                }
            }

            offset += (tag->size + 7u) & ~7u;
        }

        pmm_reserve_address_range(mbi_addr, mbi_addr + mbi_size);
    }

    /* Frame 0 (the NULL sentinel) and all of low memory. */
    pmm_reserve_address_range(0u, 0x100000u);

    /* The loaded kernel image. */
    pmm_reserve_address_range(kernel_start, kernel_end);
}

uint32_t pmm_alloc_frame(void)
{
    if (pmm_free == 0u)
    {
        return 0u;
    }

    const uint32_t window = pmm_search_end + 1u;

    for (uint32_t i = 0u; i < window; i++)
    {
        const uint32_t frame = (pmm_next_search + i) % window;

        if (!bitmap_get(frame))
        {
            bitmap_set(frame);
            pmm_free--;

            pmm_next_search = frame + 1u;
            if (pmm_next_search > pmm_search_end)
            {
                pmm_next_search = 0u;
            }

            if (event_sink)
            {
                event_sink(MODULE_MEMORY, SEVERITY_INFO, EVENT_PMM_ALLOC,
                           EVENT_PID_NONE, frame * PMM_FRAME_SIZE, 0u, 0u, 0u);
            }

            return frame * PMM_FRAME_SIZE;
        }
    }

    return 0u;
}

void pmm_free_frame(uint32_t address)
{
    const uint32_t frame = address / PMM_FRAME_SIZE;

    if (frame >= PMM_MAX_FRAMES || !bitmap_get(frame))
    {
        return;
    }

    bitmap_clear(frame);
    pmm_free++;

    if (frame > pmm_search_end)
    {
        pmm_search_end = frame;
    }

    if (frame < pmm_next_search)
    {
        pmm_next_search = frame;
    }

    if (event_sink)
    {
        event_sink(MODULE_MEMORY, SEVERITY_INFO, EVENT_PMM_FREE,
                   EVENT_PID_NONE, address, 0u, 0u, 0u);
    }
}

uint32_t pmm_total_frames(void)
{
    return pmm_total;
}

uint32_t pmm_free_frames(void)
{
    return pmm_free;
}

uint32_t pmm_used_frames(void)
{
    return pmm_total - pmm_free;
}

uint32_t pmm_memory_size(void)
{
    return pmm_mem_bytes;
}

uint32_t pmm_region_count(void)
{
    return pmm_region_count_val;
}

const struct pmm_region* pmm_regions(void)
{
    return pmm_regions_arr;
}