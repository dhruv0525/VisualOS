/* SPDX-License-Identifier: MIT
 *
 * VisualOS - heap.c
 *
 * Purpose:
 *   Implements the kernel heap allocator.
 *
 * Responsibility:
 *   Provides a first-fit free-list kmalloc/kfree over a fixed region,
 *   coalescing adjacent free blocks on every free.
 *
 * Milestone:
 *   M3 - Memory Management
 */

#include "heap.h"

#include <stdint.h>

#include "../events/event_emit.h"

/*
 * Weak storage so this module links in host-only builds (kernel/tests)
 * without the events subsystem; the kernel's strong definition in
 * event_emit.c overrides it and event_sink is bound to emit_event.
 */
__attribute__((weak)) event_sink_fn event_sink = NULL;

/*
 * Every block is preceded by this header. Used and free blocks are
 * laid out contiguously in address order so the region can be walked
 * and coalesced by size arithmetic alone.
 */
struct heap_block
{
    size_t size;   /* total block size, header included */
    uint32_t in_use; /* 0 = free, 1 = allocated */
    uint32_t magic;  /* sanity tag for kfree */
    struct heap_block* next; /* next free block; only valid when free */
};

#define HEAP_BLOCK_MAGIC 0x48454150u /* "HEAP" */

/*
 * All returned pointers and all block boundaries are 8-byte aligned.
 */
#define HEAP_ALIGN     8u
#define HEAP_MIN_BLOCK (sizeof(struct heap_block) + HEAP_ALIGN)

static struct heap_block* heap_first_free;
static struct heap_block* heap_start_block;
static const uint8_t* heap_region_end;

/*
 * Walks the entire region in address order, coalescing adjacent free
 * blocks, then rebuilds the free list from the survivors.
 */
static void heap_rebuild(void)
{
    heap_first_free = NULL;
    struct heap_block* last = NULL;

    struct heap_block* b = heap_start_block;

    while ((const uint8_t*)b < heap_region_end)
    {
        if (b->size == 0)
        {
            b = (struct heap_block*)((uint8_t*)b + HEAP_MIN_BLOCK);
            continue;
        }

        if (b->in_use == 0u)
        {
            while (1)
            {
                struct heap_block* n =
                    (struct heap_block*)((uint8_t*)b + b->size);

                if ((const uint8_t*)n >= heap_region_end || n->in_use != 0u)
                {
                    break;
                }

                b->size += n->size;
            }

            b->next = NULL;

            if (heap_first_free == NULL)
            {
                heap_first_free = b;
            }
            else
            {
                last->next = b;
            }

            last = b;
        }

        b = (struct heap_block*)((uint8_t*)b + b->size);
    }
}

void heap_initialize(void* base, size_t size)
{
    const uintptr_t align_mask = (uintptr_t)(HEAP_ALIGN - 1u);

    const uint8_t* start =
        (const uint8_t*)(((uintptr_t)base + align_mask) & ~align_mask);
    const uint8_t* end = (const uint8_t*)base + size;

    heap_start_block = (struct heap_block*)start;
    heap_region_end = end;

    heap_start_block->size = (size_t)(end - start);
    heap_start_block->in_use = 0u;
    heap_start_block->magic = HEAP_BLOCK_MAGIC;
    heap_start_block->next = NULL;

    heap_first_free = heap_start_block;
}

void* kmalloc(size_t size)
{
    if (size == 0u)
    {
        return NULL;
    }

    if (size > (size_t)-1 - (HEAP_ALIGN - 1u))
    {
        return NULL;
    }

    size = (size + (HEAP_ALIGN - 1u)) & ~(size_t)(HEAP_ALIGN - 1u);

    const size_t need = sizeof(struct heap_block) + size;

    if (need < size)
    {
        return NULL;
    }

    struct heap_block* prev = NULL;
    struct heap_block* b = heap_first_free;

    while (b != NULL)
    {
        if (b->size >= need)
        {
            if (b->size >= need + HEAP_MIN_BLOCK)
            {
                struct heap_block* rem =
                    (struct heap_block*)((uint8_t*)b + need);

                rem->size = b->size - need;
                rem->in_use = 0u;
                rem->magic = HEAP_BLOCK_MAGIC;
                rem->next = b->next;

                if (prev != NULL)
                {
                    prev->next = rem;
                }
                else
                {
                    heap_first_free = rem;
                }

                b->size = need;
            }
            else
            {
                if (prev != NULL)
                {
                    prev->next = b->next;
                }
                else
                {
                    heap_first_free = b->next;
                }
            }

            b->next = NULL;
            b->in_use = 1u;

            {
                void* result = (uint8_t*)b + sizeof(struct heap_block);

                if (event_sink)
                {
                    event_sink(MODULE_MEMORY, SEVERITY_DEBUG, EVENT_HEAP_ALLOC,
                               EVENT_PID_NONE, (uint32_t)(uintptr_t)result,
                               (uint32_t)size, 0u, 0u);
                }

                return result;
            }
        }

        prev = b;
        b = b->next;
    }

    return NULL;
}

void kfree(void* ptr)
{
    if (ptr == NULL)
    {
        return;
    }

    struct heap_block* b =
        (struct heap_block*)((uint8_t*)ptr - sizeof(struct heap_block));

    if (b->magic != HEAP_BLOCK_MAGIC || b->in_use == 0u)
    {
        return;
    }

    b->in_use = 0u;
    heap_rebuild();

    if (event_sink)
    {
        event_sink(MODULE_MEMORY, SEVERITY_DEBUG, EVENT_HEAP_FREE,
                   EVENT_PID_NONE, (uint32_t)(uintptr_t)ptr, 0u, 0u, 0u);
    }
}

size_t heap_free_space(void)
{
    size_t total = 0u;

    for (struct heap_block* b = heap_first_free; b != NULL; b = b->next)
    {
        total += b->size;
    }

    return total;
}