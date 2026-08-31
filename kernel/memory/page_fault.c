/* SPDX-License-Identifier: MIT
 *
 * VisualOS - page_fault.c
 *
 * Purpose:
 *   Implements the page fault handler.
 *
 * Responsibility:
 *   Decodes CR2 and the ISR14 error code into a readable diagnostic
 *   and escalates to the panic path.
 *
 *   Event emission for the bridge visualizer is deferred to a later
 *   milestone (M6), so no event dependency exists yet.
 *
 * Milestone:
 *   M3 - Memory Management
 */

#include "page_fault.h"

#include <stdint.h>

#include "../arch/x86/isr.h"
#include "../diagnostics/panic.h"
#include "../events/event_emit.h"
#include "../lib/printf.h"
#include "../process/process.h"

/*
 * Error code bit layout for CPU exception 14.
 */
#define PF_PRESENT  (1u << 0) /* 0 = not present, 1 = protection violation */
#define PF_WRITE    (1u << 1) /* 0 = read,       1 = write              */
#define PF_USER     (1u << 2) /* 0 = supervisor, 1 = user mode          */
#define PF_IFETCH   (1u << 4) /* 1 = instruction fetch                  */

static uint32_t cpu_cr2(void)
{
    uint32_t value;

    __asm__ volatile("mov %%cr2, %0" : "=r"(value));
    return value;
}

void page_fault_handle(struct interrupt_frame* frame)
{
    const uint32_t cr2 = cpu_cr2();
    const uint32_t err = frame->err_code;

    kprintf(
        "Page fault at 0x%x (eip=%x), error=0x%x: ",
        cr2,
        frame->eip,
        err);

    if (err & PF_PRESENT)
    {
        kprintf("protection violation");
    }
    else
    {
        kprintf("page not present");
    }

    if (err & PF_IFETCH)
    {
        kprintf(" (code fetch)");
    }
    else
    {
        kprintf(" (%s)", (err & PF_WRITE) ? "write" : "read");
    }

    if (err & PF_USER)
    {
        kprintf(" in user mode\n");
    }
    else
    {
        kprintf(" in supervisor mode\n");
    }

    emit_event(
        MODULE_MEMORY,
        SEVERITY_WARN,
        EVENT_PAGE_FAULT,
        (process_current() != NULL) ? process_current()->pid : EVENT_PID_NONE,
        cr2,
        err,
        frame->eip,
        0u);

    panic("Page fault");
}