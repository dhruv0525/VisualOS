/* SPDX-License-Identifier: MIT
 *
 * VisualOS - event_transport.c
 *
 * Purpose:
 *   Implements the bounded ring-buffer event transport.
 *
 * Responsibility:
 *   Frames each event envelope (magic + length + checksum), buffers it
 *   in a bounded lock-free ring, and drains it to serial so the host
 *   Bridge can consume the stream. The producer path is O(1),
 *   non-blocking, allocation-free, and reentrancy-safe for nested
 *   interrupt contexts. Loss is made observable by emitting a synthetic
 *   EVENT_TRANSPORT_OVERFLOW event whenever drops have occurred.
 *
 * Milestone:
 *   M6 - Event Transport, Bridge Integration, Recording
 */

#include "event_transport.h"

#include <stdint.h>

#include "../drivers/serial.h"
#include "../drivers/timer.h"
#include "../lib/string.h"

/*
 * Fixed ring capacity in bytes.
 *
 * Sized so a burst of events (context switches, syscalls, faults, boot
 * memory allocations) has room to queue before the consumer drains to
 * serial. Events are sparse relative to kprintf traffic, so 16 KiB holds
 * several hundred frames and survives the pre-scheduler boot burst that
 * is drained once before the scheduler starts.
 */
#define EVENT_RING_SIZE 16384u

/*
 * Static ring buffer and pointers. Single producer / single consumer on
 * a single CPU make the head/tail/count protocol lock-free.
 */
static uint8_t event_ring[EVENT_RING_SIZE];
static volatile uint16_t event_head;
static volatile uint16_t event_tail;
static volatile uint16_t event_count;

static uint32_t event_sequence;
static uint32_t event_dropped;
static uint32_t event_overflow_reported;

/*
 * Reentrancy depth for emission in nested interrupt contexts. When a
 * nested emit arrives while interrupts are already disabled, only the
 * outermost emit separates the cli/sti pair.
 */
static unsigned int event_emit_depth;

/*
 * Saves and restores the interrupt flag so the critical section can
 * re-enable interrupts exactly as they were before it started. This is
 * essential when submitting from interrupt context (IF already 0): an
 * unconditional sti would wrongly re-enable interrupts mid-ISR.
 */
static inline uint32_t event_flags_save(void)
{
    uint32_t flags;

    __asm__ volatile("pushfl\n\tpopl %0" : "=r"(flags));
    return flags;
}

static inline void event_flags_restore(uint32_t flags)
{
    __asm__ volatile("pushl %0\n\tpopfl" : : "r"(flags) : "memory");
}

static inline void event_cli(void)
{
    __asm__ volatile("cli");
}

/*
 * Computes the XOR checksum over the envelope payload bytes.
 */
static uint8_t event_compute_checksum(const event_envelope_t* env)
{
    const uint8_t* p = (const uint8_t*)env;
    uint8_t sum = 0u;
    unsigned int i;

    for (i = 0u; i < EVENT_ENVELOPE_SIZE; i++)
    {
        sum ^= p[i];
    }

    return sum;
}

/*
 * Appends one byte to the ring, wrapping as needed. Caller guarantees
 * free space exists.
 */
static void event_ring_push_byte(uint8_t byte)
{
    event_ring[event_tail] = byte;
    event_tail = (uint16_t)((event_tail + 1u) % EVENT_RING_SIZE);
    event_count++;
}

/*
 * Frames and queues a single envelope. Returns 1 on success, 0 when the
 * ring had insufficient capacity (caller applies drop policy).
 */
static int event_transport_queue(const event_envelope_t* envelope)
{
    const uint16_t frame_len = (uint16_t)EVENT_FRAME_SIZE;
    const uint8_t checksum = event_compute_checksum(envelope);
    const uint8_t* payload = (const uint8_t*)envelope;
    unsigned int i;

    if (EVENT_RING_SIZE - event_count < frame_len)
    {
        return 0;
    }

    event_ring_push_byte(EVENT_MAGIC_BYTE0);
    event_ring_push_byte(EVENT_MAGIC_BYTE1);
    event_ring_push_byte((uint8_t)(EVENT_ENVELOPE_SIZE & 0xFFu));
    event_ring_push_byte((uint8_t)((EVENT_ENVELOPE_SIZE >> 8) & 0xFFu));

    for (i = 0u; i < EVENT_ENVELOPE_SIZE; i++)
    {
        event_ring_push_byte(payload[i]);
    }

    event_ring_push_byte(checksum);

    event_sequence++;
    return 1;
}

/*
 * Fills an envelope describing transport loss so it can be queued as a
 * synthetic EVENT_TRANSPORT_OVERFLOW event.
 */
static void event_transport_build_overflow(event_envelope_t* out,
                                           uint32_t dropped)
{
    out->version = EVENT_PROTOCOL_VERSION;
    out->flags = 0u;
    out->cpu = 0u;
    out->module = MODULE_TRANSPORT;
    out->severity = SEVERITY_WARN;
    out->reserved = 0u;
    out->timestamp = timer_ticks();
    out->sequence = event_sequence;
    out->event_id = EVENT_TRANSPORT_OVERFLOW;
    out->pid = EVENT_PID_NONE;
    out->arg0 = dropped;
    out->arg1 = 0u;
    out->arg2 = 0u;
    out->related_id = 0u;
}

void event_transport_initialize(void)
{
    event_head = 0u;
    event_tail = 0u;
    event_count = 0u;
    event_sequence = 0u;
    event_dropped = 0u;
    event_overflow_reported = 0u;
    event_emit_depth = 0u;
    memset((void*)event_ring, 0u, sizeof(event_ring));
}

uint32_t event_transport_sequence(void)
{
    return event_sequence;
}

uint32_t event_transport_dropped_frames(void)
{
    return event_dropped;
}

void event_transport_submit(const event_envelope_t* envelope)
{
    event_envelope_t overflow;
    int was_outer;
    int had_room;
    uint32_t flags;

    if (event_emit_depth == 0u)
    {
        was_outer = 1;
        flags = event_flags_save();
        event_cli();
    }
    else
    {
        was_outer = 0;
        flags = 0u;
    }
    event_emit_depth++;

    had_room = event_transport_queue(envelope);
    if (!had_room)
    {
        event_dropped++;
    }

    /*
     * Report cumulative drops once the ring has recovered so that loss
     * is observable in the stream. Defers while the ring is still full.
     */
    if (event_dropped != event_overflow_reported)
    {
        event_transport_build_overflow(&overflow, event_dropped);
        if (event_transport_queue(&overflow))
        {
            event_overflow_reported = event_dropped;
        }
    }

    event_emit_depth--;
    if (was_outer)
    {
        event_flags_restore(flags);
    }
}

/*
 * Pops one byte from the ring, or -1 when empty. Used by consumers.
 */
static int event_ring_pop(void)
{
    uint8_t byte;

    if (event_count == 0u)
    {
        return -1;
    }

    byte = event_ring[event_head];
    event_head = (uint16_t)((event_head + 1u) % EVENT_RING_SIZE);
    event_count--;
    return byte;
}

void event_transport_drain_nonblocking(void)
{
    int byte;

    while ((byte = event_ring_pop()) >= 0)
    {
        if (!serial_write_byte_nonblocking((uint8_t)byte))
        {
            /*
             * Transmitter busy: put the byte back and stop so we do not
             * stall from interrupt context.
             */
            event_head = (uint16_t)((event_head + EVENT_RING_SIZE - 1u)
                                     % EVENT_RING_SIZE);
            event_count++;
            break;
        }
    }
}

void event_transport_drain_all(void)
{
    int byte;

    while ((byte = event_ring_pop()) >= 0)
    {
        serial_write_byte_nonblocking((uint8_t)byte);
    }
}
