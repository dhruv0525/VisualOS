/*
 * SPDX-License-Identifier: MIT
 *
 * VisualOS - user/hello.c
 *
 * Purpose:
 *   A freestanding ring-3 user program used to exercise the M5 syscall
 *   interface and ELF loader.
 *
 * Responsibility:
 *   Runs entirely in user mode, issuing int 0x80 syscalls (write,
 *   getpid, exit) to demonstrate the ring-3 -> ring-0 privilege
 *   transition and per-process address spaces.
 *
 * Milestone:
 *   M5 - System Calls and User Mode
 */

/*
 * User syscall ABI (int 0x80):
 *   EAX = syscall number, EBX/ECX/EDX = args, result in EAX.
 */
#define SYS_WRITE  1
#define SYS_GETPID 2
#define SYS_EXIT   3

static int user_write(int fd, const char* buf, unsigned len)
{
    int ret;

    __asm__ volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(SYS_WRITE), "b"(fd), "c"(buf), "d"(len)
        : "memory");

    return ret;
}

static unsigned user_getpid(void)
{
    unsigned ret;

    __asm__ volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(SYS_GETPID)
        : "memory");

    return ret;
}

static void user_exit(void)
{
    __asm__ volatile("int $0x80" : : "a"(SYS_EXIT) : "memory");

    for (;;)
    {
    }
}

static void user_puts(const char* s)
{
    unsigned len = 0u;

    while (s[len] != 0)
    {
        len++;
    }

    user_write(1, s, len);
}

static void user_utoa(unsigned value, char* out)
{
    char tmp[12];
    int i = 0;

    if (value == 0u)
    {
        tmp[i++] = '0';
    }

    while (value != 0u)
    {
        tmp[i++] = (char)('0' + (value % 10u));
        value /= 10u;
    }

    int j = 0;
    while (i > 0)
    {
        out[j++] = tmp[--i];
    }

    out[j] = 0;
}

void _start(void)
{
    const unsigned pid = user_getpid();
    char n[16];

    /* Print an identifying line several times to allow preemption
     * (round-robin among user/kernel processes) to interleave. */
    for (unsigned iter = 0u; iter < 3u; iter++)
    {
        user_puts("user mode: pid=");
        user_utoa(pid, n);
        user_puts(n);
        user_puts(" iter=");
        user_utoa(iter, n);
        user_puts(n);
        user_puts("\n");
    }

    user_exit();
}
