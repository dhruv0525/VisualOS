/*
 * SPDX-License-Identifier: MIT
 *
 * VisualOS
 *
 * File: kernel.c
 * Purpose:
 *   Entry point of the VisualOS kernel after boot.
 *   Brings up the runtime library/drivers, the M2 interrupt
 *   infrastructure, the M3 memory management stack (PMM, paging,
 *   VMM, heap), and the M4 process/scheduler subsystem.
 *
 * Milestone:
 *   M5
 */

#include "arch/x86/gdt.h"
#include "arch/x86/idt.h"
#include "arch/x86/pic.h"
#include "arch/x86/tss.h"
#include "diagnostics/panic.h"
#include "drivers/serial.h"
#include "drivers/timer.h"
#include "drivers/vga_text.h"
#include "events/event_emit.h"
#include "events/event_transport.h"
#include "lib/printf.h"
#include "lib/string.h"
#include "memory/heap.h"
#include "memory/paging.h"
#include "memory/pmm.h"
#include "memory/vmm.h"
#include "process/elf_loader.h"
#include "process/process.h"
#include "scheduler/scheduler.h"
#include "syscall/syscall.h"

/*
 * Kernel image bounds exported by linker.ld.
 */
extern uint8_t _kernel_start[];
extern uint8_t _kernel_end[];

/*
 * Multiboot2 boot info pointer saved by boot.asm.
 */
extern uint32_t multiboot_info_ptr;

/*
 * Embedded ring-3 user program (exported by user_embed.asm).
 */
extern uint8_t hello_elf_start[];
extern uint8_t hello_elf_end[];

#define TIMER_FREQUENCY_HZ 100
#define TIMER_DEMO_TICKS   100
#define TIMER_DEMO_SAMPLES 5

/*
 * Anonymous virtual region for the 1 MiB kernel heap.
 *
 * 0x80000000 sits in unmapped space (the identity map only covers
 * physical RAM), so backing it exercises a real VMM mapping.
 */
#define HEAP_VADDR 0x80000000u
#define HEAP_SIZE  0x100000u

/*
 * Busy-waits until count timer ticks have elapsed.
 */
static void timer_delay(uint32_t count)
{
    const uint32_t start = timer_ticks();

    while (timer_ticks() - start < count)
    {
    }
}

/*
 * Prints periodic tick samples to prove IRQ0 is firing.
 */
static void timer_verify(void)
{
    for (int i = 0; i < TIMER_DEMO_SAMPLES; i++)
    {
        timer_delay(TIMER_DEMO_TICKS);
        kprintf("timer: ticks=%u\n", timer_ticks());
    }
}

/*
 * Exercises kmalloc/kfree: allocates blocks of varied sizes, fills
 * them, checks alignment, frees everything, and confirms the heap
 * returns to its original free space (coalescing worked).
 */
static void heap_verify(void)
{
    const size_t free_before = heap_free_space();
    enum { BLOCK_COUNT = 8 };
    void* blocks[BLOCK_COUNT];
    size_t sizes[BLOCK_COUNT];

    for (int i = 0; i < BLOCK_COUNT; i++)
    {
        sizes[i] = (size_t)(i + 1) * 37u;
        blocks[i] = kmalloc(sizes[i]);

        if (blocks[i] == NULL || ((uintptr_t)blocks[i] & 7u) != 0u)
        {
            panic("kmalloc alignment/allocation failure");
        }

        memset(blocks[i], i + 1, sizes[i]);

        const uint8_t* p = (const uint8_t*)blocks[i];
        if (p[0] != i + 1 || p[sizes[i] - 1] != i + 1)
        {
            panic("heap fill verification failed");
        }
    }

    for (int i = 0; i < BLOCK_COUNT; i++)
    {
        kfree(blocks[i]);
    }

    if (heap_free_space() != free_before)
    {
        panic("heap free space did not recover after kfree");
    }

    kprintf("Heap verified: kmalloc/kfree %d blocks (%u bytes free)\n",
            BLOCK_COUNT, (unsigned)heap_free_space());
}

/*
 * Simple test processes that print their PID periodically.
 */
static void test_process_a(void)
{
    __asm__ volatile("sti");
    uint32_t count = 0;
    for (;;)
    {
        kprintf("Process A (pid=%u): tick %u\n", process_current()->pid, count++);
        for (volatile int i = 0; i < 1000000; i++);
    }
}

static void test_process_b(void)
{
    __asm__ volatile("sti");
    uint32_t count = 0;
    for (;;)
    {
        kprintf("Process B (pid=%u): tick %u\n", process_current()->pid, count++);
        for (volatile int i = 0; i < 1000000; i++);
    }
}

/*
 * Loads the embedded ring-3 ELF user program and spawns two user
 * processes from it (each with its own address space). Returns the
 * number of user processes created.
 */
static uint32_t load_user_demo(void)
{
    const size_t blob_size = (size_t)(hello_elf_end - hello_elf_start);
    uint32_t created = 0;

    for (int i = 0; i < 2; i++)
    {
        struct elf_load_result res;

        if (elf_load_user_process(hello_elf_start, blob_size, &res) != 0)
        {
            kprintf("ELF load failed for user program %d\n", i);
            continue;
        }

        const uint32_t pid =
            process_create_user(res.page_directory, res.entry, res.user_stack_top);

        if (pid != 0u)
        {
            kprintf("Loaded user program: pid=%u entry=0x%x stack=0x%x\n",
                    pid, res.entry, res.user_stack_top);
            created++;
        }
    }

    return created;
}

void kernel_main(void)
{
    char banner[24];

    vga_initialize();
    serial_initialize();

    event_transport_initialize();

    /* Bind the host-compiled memory modules' event sink to the kernel
     * event emitter so pmm/heap allocation events flow once running. */
    event_sink = emit_event;

    __asm__ volatile("cli");

    kprintf("VisualOS booting (M6)\n");

    strcpy(banner, "VisualOS");
    strcat(banner, " M5");
    kprintf("runtime: strlen(\"%s\") = %d\n", banner, (int)strlen(banner));

    gdt_initialize();
    kprintf("GDT initialized\n");

    tss_initialize();
    kprintf("TSS initialized\n");

    idt_initialize();
    kprintf("IDT initialized\n");

    pic_initialize();
    kprintf("PIC initialized (IRQ0 unmasked)\n");

    timer_initialize(TIMER_FREQUENCY_HZ);
    kprintf("Timer initialized: %d Hz\n", TIMER_FREQUENCY_HZ);

    pmm_initialize_from_multiboot(
        multiboot_info_ptr,
        (uint32_t)(uintptr_t)_kernel_start,
        (uint32_t)(uintptr_t)_kernel_end);

    kprintf("PMM initialized: %u KiB usable (%u frames free)\n",
            pmm_memory_size() / 1024u, pmm_free_frames());

    paging_initialize();
    kprintf("Paging built: %u regions identity-mapped\n", pmm_region_count());

    paging_enable();
    kprintf("Paging enabled (VGA window at 0x%x)\n",
            vmm_get_mapping(0xB8000u));

    if (vmm_map_anon_region(HEAP_VADDR, HEAP_SIZE, VMM_PAGE_WRITABLE) != 0)
    {
        panic("heap region mapping failed");
    }

    heap_initialize((void*)(uintptr_t)HEAP_VADDR, HEAP_SIZE);

    kprintf("Heap initialized: %u KiB at 0x%x backed by frame 0x%x\n",
            HEAP_SIZE / 1024u,
            HEAP_VADDR,
            vmm_get_mapping(HEAP_VADDR));

    process_initialize();
    kprintf("Process subsystem initialized\n");

    scheduler_initialize();
    kprintf("Scheduler initialized\n");

    syscall_initialize();
    kprintf("Syscall interface initialized (int 0x80)\n");

    process_create(test_process_a);
    process_create(test_process_b);
    kprintf("Created 2 kernel processes\n");

    const uint32_t user_count = load_user_demo();
    kprintf("Created %u user process(es)\n", user_count);

    kprintf("Enabling interrupts\n");
    __asm__ volatile("sti");

    timer_verify();
    heap_verify();

    kprintf("Memory verified: %u frames free after heap\n",
            pmm_free_frames());
    kprintf("Timer verified: %u total ticks\n", timer_ticks());

    emit_event(MODULE_PROCESS, SEVERITY_INFO, EVENT_KERNEL_BOOT,
               EVENT_PID_NONE, (uint32_t)(uintptr_t)_kernel_start,
               (uint32_t)(uintptr_t)_kernel_end, timer_ticks(), 0u);

    event_transport_drain_all();

    scheduler_start();
}