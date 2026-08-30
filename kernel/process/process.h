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
 *   M5 - System Calls and User Mode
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

    /* M5: per-process address space. NULL for kernel processes (which
     * run on the kernel page directory); the user page directory for
     * user processes. Switched into CR3 on context switch. */
    uint32_t* page_directory;

    /* M5: user-mode entry state. The first time a user process is
     * scheduled, the user_entry_trampoline iret's to this state. */
    uint32_t user_eip;
    uint32_t user_esp;
    uint32_t user_eflags;
    uint16_t user_cs;
    uint16_t user_ss;
    uint8_t is_user;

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
 * Creates a new user process that begins execution in ring 3 at
 * entry_eip with its own address space (created from the given
 * page directory) and the given user stack top.
 * Returns the PID on success, or 0 on failure.
 */
uint32_t process_create_user(
    uint32_t* page_directory,
    uint32_t entry_eip,
    uint32_t user_stack_top);

/*
 * Switches to the running process's allocated kernel stack and invokes
 * the user entry trampoline (used for the first scheduling of a user
 * process). Called from context_switch.asm.
 */
void process_enter_user(void) __attribute__((noreturn));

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