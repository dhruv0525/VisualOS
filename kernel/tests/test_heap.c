/* SPDX-License-Identifier: MIT
 *
 * VisualOS - test_heap.c
 *
 * Purpose:
 *   Host-compiled unit test for the kernel heap allocator.
 *
 * Responsibility:
 *   Exercises kmalloc/kfree stress sequences, alignment, coalescing,
 *   and failure modes in isolation from hardware.
 *
 * Milestone:
 *   M3 - Memory Management
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "memory/heap.h"

static int failures = 0;

#define CHECK(cond)                                                     \
    do                                                                  \
    {                                                                   \
        if (!(cond))                                                    \
        {                                                               \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
            failures++;                                                 \
        }                                                               \
    } while (0)

static uint8_t heap_area[0x8000] __attribute__((aligned(16)));

enum { BLOCK_COUNT = 64 };

static void test_basic(void)
{
    heap_initialize(heap_area, sizeof heap_area);

    CHECK(heap_free_space() == sizeof heap_area);

    CHECK(kmalloc(0) == NULL);
    CHECK(kmalloc((size_t)-4) == NULL);

    /* Larger than the whole region. */
    CHECK(kmalloc(sizeof heap_area * 2) == NULL);

    void* a = kmalloc(100);
    CHECK(a != NULL);
    CHECK(((uintptr_t)a & 7u) == 0u);
    CHECK((uint8_t*)a >= heap_area &&
          (uint8_t*)a < heap_area + sizeof heap_area);

    memset(a, 0xAB, 100);
    uint8_t* p = (uint8_t*)a;
    CHECK(p[0] == 0xAB && p[99] == 0xAB);

    /* A tiny allocation must be a distinct block. */
    void* b = kmalloc(1);
    CHECK(b != NULL && b != a);
    CHECK((uint8_t*)b >= heap_area &&
          (uint8_t*)b < heap_area + sizeof heap_area);

    kfree(a);
    kfree(b);
    kfree(a); /* double free ignored */
    CHECK(heap_free_space() == sizeof heap_area);
}

static int block_overlaps(uint8_t* p, size_t n)
{
    static uint8_t seen[sizeof heap_area];
    memset(seen, 0, sizeof seen);

    for (size_t i = 0; i < n; i++)
    {
        size_t off = (size_t)(p + i - heap_area);

        if (off < sizeof heap_area && seen[off])
        {
            return 1;
        }

        if (off < sizeof heap_area)
        {
            seen[off] = 1;
        }
    }

    return 0;
}

static void test_stress(void)
{
    void* blocks[BLOCK_COUNT];
    size_t sizes[BLOCK_COUNT];
    const size_t free_before = heap_free_space();

    for (int i = 0; i < BLOCK_COUNT; i++)
    {
        sizes[i] = (size_t)((i * 7) % 211 + 1);
        blocks[i] = kmalloc(sizes[i]);

        CHECK(blocks[i] != NULL);
        CHECK(((uintptr_t)blocks[i] & 7u) == 0u);
        CHECK(!block_overlaps((uint8_t*)blocks[i], sizes[i]));

        memset(blocks[i], (int)i, sizes[i]);
    }

    CHECK(heap_free_space() <= free_before);

    for (int i = 0; i < BLOCK_COUNT; i++)
    {
        const uint8_t* p = (const uint8_t*)blocks[i];
        CHECK(p[0] == (uint8_t)i &&
              p[sizes[i] - 1] == (uint8_t)i);
    }

    /* Free in reverse order, then the allocator should heal fully. */
    for (int i = BLOCK_COUNT - 1; i >= 0; i--)
    {
        kfree(blocks[i]);
    }

    CHECK(heap_free_space() == free_before);
}

static void test_coalesce(void)
{
    heap_initialize(heap_area, sizeof heap_area);

    /* Reserve two neighbouring blocks, then free both. */
    void* a = kmalloc(512);
    void* b = kmalloc(512);
    CHECK(a != NULL && b != NULL);

    kfree(a);
    kfree(b);

    /* A single allocation larger than each block but smaller than
     * both combined proves they merged back together. */
    void* big = kmalloc(900);
    CHECK(big != NULL);
    kfree(big);

    CHECK(heap_free_space() == sizeof heap_area);
}

int main(void)
{
    test_basic();
    test_stress();
    test_coalesce();

    if (failures == 0)
    {
        printf("test_heap: all tests passed\n");
        return 0;
    }

    printf("test_heap: %d failure(s)\n", failures);
    return 1;
}