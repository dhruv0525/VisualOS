/* SPDX-License-Identifier: MIT
 *
 * VisualOS - heap.h
 *
 * Purpose:
 *   Declares the kernel heap allocator API.
 *
 * Responsibility:
 *   Defines the kmalloc/kfree interface over a fixed, pre-mapped
 *   virtual region.
 *
 * Milestone:
 *   M3 - Memory Management
 */

#ifndef VISUALOS_HEAP_H
#define VISUALOS_HEAP_H

#include <stddef.h>

/*
 * Initializes the heap over the byte range [base, base + size).
 *
 * base should point at the start of an already-mapped virtual region.
 */
void heap_initialize(void* base, size_t size);

/*
 * Allocates size bytes of heap memory using a first-fit free list.
 *
 * Returns a sufficiently aligned pointer, or NULL on failure.
 */
void* kmalloc(size_t size);

/*
 * Releases a block allocated by kmalloc.
 *
 * Freeing NULL is a no-op; freeing an already-free block is ignored.
 * Coalescing runs on each free to keep the free list compact.
 */
void kfree(void* ptr);

/*
 * Returns the total bytes available across all free blocks.
 */
size_t heap_free_space(void);

#endif