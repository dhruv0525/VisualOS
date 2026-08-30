/* SPDX-License-Identifier: MIT
 *
 * VisualOS - syscall.h
 *
 * Purpose:
 *   Declares the syscall dispatch API.
 *
 * Responsibility:
 *   Defines the syscall number table and dispatch entry point.
 *
 * Milestone:
 *   M5 - System Calls and User Mode
 */

#ifndef VISUALOS_SYSCALL_H
#define VISUALOS_SYSCALL_H

#include <stdint.h>

#include "../arch/x86/isr.h"

/*
 * Syscall numbers. Placed in EAX before `int 0x80`.
 */
#define SYSCALL_WRITE  1
#define SYSCALL_GETPID 2
#define SYSCALL_EXIT   3

/*
 * Syscall write() helper: prints a length-bounded byte buffer to the
 * console and serial port. This is the user-facing entry point that user
 * programs call; it performs `int 0x80`.
 *
 *   fd     - file descriptor (ignored; only stdout, fd 1, is supported)
 *   buf    - pointer to the data to write
 *   count  - number of bytes to write
 *
 * Returns the number of bytes written, or -1 on failure.
 */
int sys_write(int fd, const char* buf, uint32_t count);

/*
 * Syscall getpid() helper: returns the PID of the calling process.
 */
uint32_t sys_getpid(void);

/*
 * Syscall exit() helper: terminates the calling process. Never returns.
 */
void sys_exit(void) __attribute__((noreturn));

/*
 * Dispatches the syscall whose number is in EAX using the register frame
 * captured by the `int 0x80` entry stub. Returns the value to leave in
 * EAX after returning to user space.
 */
uint32_t syscall_dispatch(struct interrupt_frame* frame);

/*
 * Initializes the syscall interface: registers the `int 0x80` vector as
 * a ring 3 interrupt gate. Called during kernel init.
 */
void syscall_initialize(void);

#endif
