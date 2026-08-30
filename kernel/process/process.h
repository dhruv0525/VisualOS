/* SPDX-License-Identifier: MIT
 *
 * VisualOS - process.h
 *
 * Purpose:
 *   Declares the Process Control Block and process API.
 *
 * Responsibility:
 *   Defines PCB layout, creation, and exit interface.
 *
 * Milestone:
 *   M4 - Process Management
 */

#ifndef VISUALOS_PROCESS_H
#define VISUALOS_PROCESS_H

#include <stdint.h>
#include <stddef.h>

#include "../arch/x86/isr.h"

/*
 * Maximum number of processes supported.
 */
#define PROCESS_MAX 16

/*
 * Process states.
 */
typedef enum process_state
{
    PROCESS_STATE_UNUSED = 0,
    PROCESS_STATE_READY,
    PROCESS_STATE_RUNNING,
    PROCESS_STATE_BLOCKED,
    PROCESS_STATE_ZOMBIE

} process_state_t;

/*
 * Saved CPU context for context switching.
 * Matches the register push/pop order in context_switch.asm.
 */
struct process_context
{
    uint32_t edi;
    uint32_t esi;
    uint32_t ebp;
    uint32_t esp;
    uint32_t ebx;
    uint32_t edx;
    uint32_t ecx;
    uint32_t eax;
    uint32_t eflags;
    uint32_t eip;
    uint32_t cs;
    uint32_t ds;
    uint32_t es;
    uint32_t fs;
    uint32_t gs;

} __attribute__((packed));

/*
 * Process Control Block.
 */
struct process
{
    uint32_t pid;
    process_state_t state;
    struct process_context context;
    uint32_t* kernel_stack_top;
    uint32_t kernel_stack_phys;
    size_t kernel_stack_size;
    void (*entry_point)(void);
    struct process* next;

} __attribute__((packed));

/*
 * Initializes the process subsystem.
 */
void process_initialize(void);

/*
 * Creates a new kernel process with the given entry function.
 * Allocates a kernel stack from the heap.
 * Returns the PID on success, or 0 on failure.
 */
uint32_t process_create(void (*entry)(void));

/*
 * Terminates the current process and schedules the next one.
 * Does not return.
 */
void process_exit(void) __attribute__((noreturn));

/*
 * Returns the currently running process, or NULL if none.
 */
struct process* process_current(void);

/*
 * Yields the CPU to the next ready process.
 */
void process_yield(void);

/*
 * Blocks the current process (moves it to BLOCKED state)
 * and schedules the next one.
 */
void process_block(void);

/*
 * Wakes up a blocked process (moves it to READY state).
 */
void process_wakeup(struct process* proc);

#endif