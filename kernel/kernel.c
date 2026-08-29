/*
 * SPDX-License-Identifier: MIT
 *
 * VisualOS
 *
 * File: kernel.c
 * Purpose:
 *   Entry point of the VisualOS kernel after boot.
 *   Brings up the runtime library/drivers and the M2 interrupt
 *   infrastructure, then verifies the PIT timer is firing.
 *
 * Milestone:
 *   M2
 */

#include "arch/x86/gdt.h"
#include "arch/x86/idt.h"
#include "arch/x86/pic.h"
#include "drivers/serial.h"
#include "drivers/timer.h"
#include "drivers/vga_text.h"
#include "lib/printf.h"
#include "lib/string.h"

#define TIMER_FREQUENCY_HZ 100
#define TIMER_DEMO_TICKS   100
#define TIMER_DEMO_SAMPLES 5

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

void kernel_main(void)
{
    char banner[24];

    vga_initialize();
    serial_initialize();

    __asm__ volatile("cli");

    kprintf("VisualOS booting (M2)\n");

    strcpy(banner, "VisualOS");
    strcat(banner, " M2");
    kprintf("runtime: strlen(\"%s\") = %d\n", banner, (int)strlen(banner));

    gdt_initialize();
    kprintf("GDT initialized\n");

    idt_initialize();
    kprintf("IDT initialized\n");

    pic_initialize();
    kprintf("PIC initialized (IRQ0 unmasked)\n");

    timer_initialize(TIMER_FREQUENCY_HZ);
    kprintf("Timer initialized: %d Hz\n", TIMER_FREQUENCY_HZ);

    kprintf("Enabling interrupts\n");
    __asm__ volatile("sti");

    timer_verify();

    kprintf("Timer verified: %u total ticks\n", timer_ticks());
    kprintf("System idle\n");

    for (;;)
    {
        __asm__ volatile("hlt");
    }
}