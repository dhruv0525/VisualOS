/* SPDX-License-Identifier: MIT
 *
 * VisualOS - process.c
 *
 * Purpose:
 *   Implements process creation/exit and context management.
 *
 * Responsibility:
 *   Manages PCB allocation, kernel stacks, and process lifecycle.
 *
 * Milestone:
 *   M4 - Process Management
 */

#include "process.h"

#include <stdint.h>
#include <stddef.h>

#include "../memory/heap.h"
#include "../arch/x86/tss.h"
#include "../arch/x86/gdt.h"
#include "../scheduler/scheduler.h"
#include "../lib/string.h"
#include "../diagnostics/panic.h"

/*
 * Kernel stack size per process (4 KiB = 1 page).
 */
#define PROCESS_KERNEL_STACK_PAGES 1
#define PROCESS_KERNEL_STACK_SIZE  (PROCESS_KERNEL_STACK_PAGES * 4096)

/*
 * Static kernel stacks for processes (identity-mapped in kernel BSS).
 * Maximum 16 processes, each with 4 KiB stack.
 */
static uint8_t process_stacks[PROCESS_MAX][PROCESS_KERNEL_STACK_SIZE]
    __attribute__((aligned(4096)));

struct process process_table[PROCESS_MAX];
struct process* current_process = NULL;
struct process* ready_list = NULL;
struct process* ready_list_tail = NULL;
uint32_t next_pid = 1;

void ready_list_add(struct process* proc)
{
    proc->state = PROCESS_STATE_READY;
    proc->next = NULL;

    if (ready_list == NULL)
    {
        ready_list = proc;
        ready_list_tail = proc;
    }
    else
    {
        ready_list_tail->next = proc;
        ready_list_tail = proc;
    }
}

struct process* ready_list_pop(void)
{
    if (ready_list == NULL)
    {
        return NULL;
    }

    struct process* proc = ready_list;
    ready_list = ready_list->next;

    if (ready_list == NULL)
    {
        ready_list_tail = NULL;
    }

    proc->next = NULL;
    return proc;
}

static struct process* process_alloc(void)
{
    for (size_t i = 0; i < PROCESS_MAX; i++)
    {
        if (process_table[i].state == PROCESS_STATE_UNUSED)
        {
            return &process_table[i];
        }
    }
    return NULL;
}

/*
 * Allocate a static kernel stack from the pre-allocated pool.
 * Returns the stack top pointer, or NULL if no stacks available.
 */
static uint32_t* process_alloc_kernel_stack(void)
{
    for (size_t i = 0; i < PROCESS_MAX; i++)
    {
        /* Use the stack if not already assigned (check pid == 0 in process table) */
        if (process_table[i].pid == 0 && process_table[i].state == PROCESS_STATE_UNUSED)
        {
            /* Return the top of the stack (stack grows down) */
            return (uint32_t*)((uintptr_t)process_stacks[i] + PROCESS_KERNEL_STACK_SIZE);
        }
    }
    return NULL;
}

static void process_free_kernel_stack(uint32_t* stack_top)
{
    /* Static stacks don't need explicit freeing; just mark as available. */
    (void)stack_top;
}

void process_initialize(void)
{
    for (size_t i = 0; i < PROCESS_MAX; i++)
    {
        process_table[i].state = PROCESS_STATE_UNUSED;
        process_table[i].pid = 0;
        process_table[i].kernel_stack_top = NULL;
        process_table[i].kernel_stack_phys = 0;
        process_table[i].kernel_stack_size = 0;
        process_table[i].entry_point = NULL;
        process_table[i].next = NULL;
    }

    current_process = NULL;
    ready_list = NULL;
    ready_list_tail = NULL;
    next_pid = 1;
}

uint32_t process_create(void (*entry)(void))
{
    if (entry == NULL)
    {
        return 0;
    }

    struct process* proc = process_alloc();
    if (proc == NULL)
    {
        return 0;
    }

    uint32_t* stack_top = process_alloc_kernel_stack();
    if (stack_top == NULL)
    {
        return 0;
    }

    proc->pid = next_pid++;
    proc->state = PROCESS_STATE_READY;
    proc->kernel_stack_top = stack_top;
    proc->kernel_stack_size = PROCESS_KERNEL_STACK_SIZE;
    proc->entry_point = entry;
    proc->next = NULL;

    uint32_t* sp = stack_top;

    /*
     * Stack layout for context_switch/schedule restore.
     * Must exactly match the pop sequence in context_switch.asm:
     *   pop gs, fs, es, ds, eax, ecx, edx, ebx, ebp, esi, edi, ebp, ret
     * Stack grows down, so first store = highest address.
     * Low -> high (esp at lowest):
     *   [gs], [fs], [es], [ds], [eax], [ecx], [edx], [ebx],
     *   [ebp], [esi], [edi], [old_ebp], [ret_addr=entry]
     * High -> low push order for creation:
     *   entry, old_ebp, edi, esi, ebp, ebx, edx, ecx, eax, ds, es, fs, gs
     * context.esp points at gs (lowest) so first pop gets gs.
     */

    sp--;
    *sp = (uint32_t)(uintptr_t)entry;    /* return address for ret (highest) */

    sp--;
    *sp = 0;                             /* dummy old_ebp */

    sp--;
    *sp = 0;                             /* edi */

    sp--;
    *sp = 0;                             /* esi */

    sp--;
    *sp = 0;                             /* ebp */

    sp--;
    *sp = 0;                             /* ebx */

    sp--;
    *sp = 0;                             /* edx */

    sp--;
    *sp = 0;                             /* ecx */

    sp--;
    *sp = 0;                             /* eax */

    sp--;
    *sp = GDT_KERNEL_DATA_SEL;           /* ds */

    sp--;
    *sp = GDT_KERNEL_DATA_SEL;           /* es */

    sp--;
    *sp = GDT_KERNEL_DATA_SEL;           /* fs */

    sp--;
    *sp = GDT_KERNEL_DATA_SEL;           /* gs (lowest, esp points here) */

    proc->context.edi = 0;
    proc->context.esi = 0;
    proc->context.ebp = 0;
    proc->context.esp = (uint32_t)(uintptr_t)sp;
    proc->context.ebx = 0;
    proc->context.edx = 0;
    proc->context.ecx = 0;
    proc->context.eax = 0;
    proc->context.eflags = 0x200;
    proc->context.eip = (uint32_t)(uintptr_t)entry;
    proc->context.cs = GDT_KERNEL_CODE_SEL;
    proc->context.ds = GDT_KERNEL_DATA_SEL;
    proc->context.es = GDT_KERNEL_DATA_SEL;
    proc->context.fs = GDT_KERNEL_DATA_SEL;
    proc->context.gs = GDT_KERNEL_DATA_SEL;

    ready_list_add(proc);

    return proc->pid;
}

void process_exit(void)
{
    if (current_process == NULL)
    {
        panic("process_exit: no current process");
    }

    struct process* proc = current_process;
    proc->state = PROCESS_STATE_ZOMBIE;

    process_free_kernel_stack(proc->kernel_stack_top);
    proc->kernel_stack_top = NULL;
    proc->kernel_stack_phys = 0;
    proc->kernel_stack_size = 0;
    proc->entry_point = NULL;

    current_process = NULL;

    schedule();
}

struct process* process_current(void)
{
    return current_process;
}

void process_yield(void)
{
    /* Let schedule() handle saving context and re-queueing.
     * It will save current_process->context.esp, change state
     * RUNNING->READY and add to ready list atomically. */
    schedule();
}

void process_block(void)
{
    if (current_process == NULL)
    {
        return;
    }

    current_process->state = PROCESS_STATE_BLOCKED;
    /* Do not clear current_process here; schedule() will save its
     * esp and see state != RUNNING so it won't re-queue it. */
    schedule();
}

void process_wakeup(struct process* proc)
{
    if (proc == NULL || proc->state != PROCESS_STATE_BLOCKED)
    {
        return;
    }

    ready_list_add(proc);
}