/* SPDX-License-Identifier: MIT
 *
 * VisualOS - syscall.c
 *
 * Purpose:
 *   Implements syscall dispatch and handlers.
 *
 * Responsibility:
 *   Implements write/exit/getpid and the int 0x80 dispatcher used by
 *   user-mode processes, plus the user-facing helpers that trigger the
 *   syscall.
 *
 * Milestone:
 *   M5 - System Calls and User Mode
 */

#include "syscall.h"

#include <stdint.h>
#include <stddef.h>

#include "../arch/x86/gdt.h"
#include "../arch/x86/idt.h"
#include "../drivers/serial.h"
#include "../drivers/vga_text.h"
#include "../events/event_emit.h"
#include "../events/event_transport.h"
#include "../process/process.h"

/*
 * Vector used for the system call entry point.
 */
#define SYSCALL_VECTOR 0x80

/*
 * Gate attribute for a ring 3 (DPL = 3) 32-bit interrupt gate:
 *   present (0x80) | DPL 3 (0x60) | 32-bit interrupt gate (0x0E).
 */
#define IDT_ATTR_INTERRUPT_GATE_USER 0xEE

/*
 * Installed via int 0x80.
 */
extern void syscall_isr(void);

/*
 * Runs a real `int 0x80` in user mode with the given syscall number in
 * EAX and up to three arguments in EBX, ECX, EDX. The return value is
 * left in EAX.
 */
static uint32_t syscall(int number, uint32_t arg1, uint32_t arg2, uint32_t arg3)
{
    uint32_t ret;

    __asm__ volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(number), "b"(arg1), "c"(arg2), "d"(arg3)
        : "memory");

    return ret;
}

void syscall_initialize(void)
{
    idt_set_gate(
        SYSCALL_VECTOR,
        (uint32_t)(uintptr_t)syscall_isr,
        GDT_KERNEL_CODE_SEL,
        IDT_ATTR_INTERRUPT_GATE_USER);
}

int sys_write(int fd, const char* buf, uint32_t count)
{
    (void)fd;

    if (buf == NULL)
    {
        return -1;
    }

    return (int)syscall(SYSCALL_WRITE, (uint32_t)(uintptr_t)buf, count, 0);
}

uint32_t sys_getpid(void)
{
    return syscall(SYSCALL_GETPID, 0, 0, 0);
}

void sys_exit(void)
{
    syscall(SYSCALL_EXIT, 0, 0, 0);
    for (;;)
    {
        __asm__ volatile("hlt");
    }
}

/*
 * Emits a byte buffer to both the VGA text console and the serial port.
 * Used by the write syscall.
 */
static void syscall_write_buffer(const char* buf, uint32_t count)
{
    for (uint32_t i = 0u; i < count; i++)
    {
        vga_put_char(buf[i]);
        serial_write_char(buf[i]);
    }
}

uint32_t syscall_dispatch(struct interrupt_frame* frame)
{
    const uint32_t number = frame->eax;
    const uint32_t arg1 = frame->ebx;
    const uint32_t arg2 = frame->ecx;
    const uint32_t arg3 = frame->edx;
    uint32_t result = 0u;
    uint32_t pid = EVENT_PID_NONE;
    uint32_t enter_seq;

    if (process_current() != NULL)
    {
        pid = process_current()->pid;
    }

    emit_event(MODULE_SYSCALL, SEVERITY_DEBUG, EVENT_SYSCALL_ENTER,
               pid, number, arg1, 0u, 0u);
    enter_seq = event_transport_sequence();

    switch (number)
    {
        case SYSCALL_WRITE:
        {
            /* ABI: EBX = fd, ECX = buf, EDX = count. */
            const char* buf = (const char*)(uintptr_t)arg2;
            uint32_t count = arg3;

            /* Sanity bound: cap very large writes to avoid runaway output. */
            if (count > 512u)
            {
                count = 512u;
            }

            if (buf != NULL)
            {
                syscall_write_buffer(buf, count);
                result = count;
            }
            else
            {
                result = (uint32_t)-1;
            }

            break;
        }

        case SYSCALL_GETPID:
            result = process_current()->pid;
            break;

        case SYSCALL_EXIT:
            process_exit();
            result = 0u;
            break;

        default:
            result = 0u;
            break;
    }

    emit_event(MODULE_SYSCALL, SEVERITY_DEBUG, EVENT_SYSCALL_EXIT,
               pid, number, result, 0u, enter_seq);

    return result;
}
