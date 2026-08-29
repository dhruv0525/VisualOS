/* SPDX-License-Identifier: MIT
 *
 * VisualOS - test_pmm.c
 *
 * Purpose:
 *   Host-compiled unit test for the physical memory manager.
 *
 * Responsibility:
 *   Exercises alloc/free frame logic, reservation, and exhaustion in
 *   isolation from hardware. The Multiboot2 discovery path is covered
 *   by the QEMU boot verification (it requires a real low-memory boot
 *   info structure).
 *
 * Milestone:
 *   M3 - Memory Management
 */

#include <stdio.h>
#include <stdint.h>

#include "memory/pmm.h"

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

static void test_region_alloc_free(void)
{
    /* 1 MiB == 256 usable frames. */
    pmm_initialize_region(0x100000u, 0x100000u);

    CHECK(pmm_total_frames() == 256);
    CHECK(pmm_free_frames() == 256);
    CHECK(pmm_memory_size() == 0x100000u);

    /* Reservations shrink the free pool only. */
    pmm_reserve_address_range(0x100000u, 0x101000u);
    CHECK(pmm_free_frames() == 255);
    CHECK(pmm_used_frames() == 1);

    const uint32_t a = pmm_alloc_frame();
    CHECK(a != 0u);
    CHECK(pmm_free_frames() == 254);

    const uint32_t b = pmm_alloc_frame();
    CHECK(b != 0u);
    CHECK(a != b);

    CHECK(a >= 0x101000u && a < 0x200000u);
    CHECK(b >= 0x101000u && b < 0x200000u);

    pmm_free_frame(a);
    CHECK(pmm_free_frames() == 254);

    pmm_free_frame(a); /* double free ignored */
    CHECK(pmm_free_frames() == 254);

    pmm_free_frame(b);
    CHECK(pmm_free_frames() == 255);

    /* Freed frames are reused. */
    const uint32_t c = pmm_alloc_frame();
    CHECK(c == a);
    pmm_free_frame(c);
}

/*
 * Builds on the shared state from test_region_alloc_free: one reserved
 * frame out of a 256-frame region, leaving 255 allocatable frames.
 */
static void test_exhaustion(void)
{
    uint32_t frames[256];
    int count = 0;

    while (1)
    {
        const uint32_t f = pmm_alloc_frame();

        if (f == 0u)
        {
            break;
        }

        frames[count++] = f;
        CHECK(f >= 0x101000u && f < 0x200000u);
        CHECK(count <= 255);
    }

    CHECK(count == 255);

    for (int i = 0; i < count; i++)
    {
        for (int j = i + 1; j < count; j++)
        {
            CHECK(frames[i] != frames[j]);
        }
    }

    for (int i = 0; i < count; i++)
    {
        pmm_free_frame(frames[i]);
    }

    CHECK(pmm_free_frames() == 255);

    const uint32_t g = pmm_alloc_frame();
    CHECK(g != 0u);
    pmm_free_frame(g);
}

int main(void)
{
    test_region_alloc_free();
    test_exhaustion();

    if (failures == 0)
    {
        printf("test_pmm: all tests passed\n");
        return 0;
    }

    printf("test_pmm: %d failure(s)\n", failures);
    return 1;
}