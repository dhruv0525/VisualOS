/* SPDX-License-Identifier: MIT
 *
 * VisualOS - event_types.h
 *
 * Purpose:
 *   Declares the common kernel event envelope, event type enum, and the
 *   module/severity identifiers shared with the host-side Bridge.
 *
 * Responsibility:
 *   Defines the shared struct (ID, timestamp, CPU, module, severity,
 *   thread/process, related event) and the framing constants that the
 *   Bridge decoder mirrors, per Architecture Addendum v1.1 Section 3.
 *   This header is the authoritative source for the wire protocol values;
 *   the Bridge copies these constants into protocol/event_schema.ts.
 *
 * Milestone:
 *   M6 - Event Transport, Bridge Integration, Recording
 */

#ifndef VISUALOS_EVENT_TYPES_H
#define VISUALOS_EVENT_TYPES_H

#include <stdint.h>

/*
 * Envelope wire layout.
 *
 * Every emitted event is serialized into this fixed, packed layout.
 * The layout is little-endian (x86 native) and intentionally fixed-size
 * so the kernel can build it with no dynamic allocation and the Bridge
 * can decode it deterministically.
 *
 *            0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F
 *      +-----+--+--+--+--+--+-----------+-----------------+
 *   0  | ver |fl|cp|mo|se|rs| timestamp (u32 LE)          |
 *      +-----+--+--+--+--+--+-----------+-----------------+
 *   8  | sequence (u32 LE)              | event_id (u32)  |
 *      +--------------------------------+-----------------+
 *  16  | pid (u32 LE)                   | arg0 (u32 LE)   |
 *      +--------------------------------+-----------------+
 *  24  | arg1 (u32 LE)                  | arg2 (u32 LE)   |
 *      +--------------------------------+-----------------+
 *  32  | related_id (u32 LE)            |
 *      +--------------------------------+
 *
 *   ver      - protocol version (EVENT_PROTOCOL_VERSION)
 *   fl       - flags (EVENT_FLAG_RELATED) bit 0
 *   cp       - cpu id (single-CPU kernel always emits 0)
 *   mo       - originating module (see event_module_id)
 *   se       - severity (see event_severity)
 *   rs       - reserved, must be 0
 *   timestamp- monotonic timer tick count at emission
 *   sequence - global monotonically increasing frame counter (loss detection)
 *   event_id - event type (see event_type_id)
 *   pid      - owning process id (0 if not process-scoped)
 *   arg0..2  - event-specific payload
 *   related_id - related event id, meaningful when EVENT_FLAG_RELATED set
 */
#define EVENT_PROTOCOL_VERSION 1u

#define EVENT_ENVELOPE_SIZE 38u

#define EVENT_FLAG_RELATED (1u << 0)

/*
 * Frame framing.
 *
 * An event frame on the wire = MAGIC(2) + LEN(2 BE-le) + ENVELOPE + CHK(1).
 *
 *   MAGIC : 0x4B 0x45  ('K' 'E') - start-of-frame marker
 *   LEN   : uint16 LE payload byte count (always EVENT_ENVELOPE_SIZE)
 *   ENVELOPE : the packed envelope above
 *   CHK   : XOR checksum over all LEN payload bytes
 *
 * The Bridge decoder scans for MAGIC, validates LEN in range and the
 * checksum, then decodes. Diagnostic (kprintf) text on the same serial
 * line that happens to contain the magic is rejected by the checksum,
 * keeping the decoder synchronized.
 */
#define EVENT_MAGIC_BYTE0 0x4Bu
#define EVENT_MAGIC_BYTE1 0x45u

#define EVENT_FRAME_PREFIX_SIZE 4u   /* magic(2) + len(2) */
#define EVENT_FRAME_CHECKSUM_SIZE 1u
#define EVENT_FRAME_SIZE (EVENT_FRAME_PREFIX_SIZE + EVENT_ENVELOPE_SIZE + \
                          EVENT_FRAME_CHECKSUM_SIZE)

/*
 * Edge-case payload lengths the Bridge must accept (a zero-length frame
 * is permitted by the framing so the decoder has a well-defined "short"
 * path; the kernel never emits one).
 */
#define EVENT_MAX_PAYLOAD_SIZE 255u

/*
 * Reserved "no process" pid sentinel used for events not owned by a
 * process (kernel-level events such as boot/timer/page-fault-global).
 */
#define EVENT_PID_NONE 0u

/*
 * Module identifiers (byte). Grouping dimension for the envelope.
 */
enum event_module_id
{
    MODULE_BOOT       = 1u,
    MODULE_INTERRUPT  = 2u,
    MODULE_MEMORY     = 3u,
    MODULE_SCHEDULER  = 4u,
    MODULE_PROCESS    = 5u,
    MODULE_SYSCALL    = 6u,
    MODULE_TIMER      = 7u,
    MODULE_TRANSPORT  = 8u
};

/*
 * Severity identifiers (byte). Ordered from most to least benign so
 * host consumers can filter by threshold.
 */
enum event_severity
{
    SEVERITY_DEBUG = 0u,
    SEVERITY_INFO  = 1u,
    SEVERITY_WARN  = 2u,
    SEVERITY_ERROR = 3u,
    SEVERITY_FATAL = 4u
};

/*
 * Event type identifiers (u32). Kerne-wide unique.
 */
enum event_type_id
{
    EVENT_KERNEL_BOOT        = 1u,  /* M : boot,   sev info   */
    EVENT_PROCESS_CREATE     = 2u,  /* M : process sev info   */
    EVENT_PROCESS_EXIT       = 3u,  /* M : process sev info   */
    EVENT_PROCESS_SWITCH     = 4u,  /* M : scheduler sev debug*/
    EVENT_SCHEDULE           = 5u,  /* M : scheduler sev debug*/
    EVENT_SYSCALL_ENTER      = 6u,  /* M : syscall  sev debug */
    EVENT_SYSCALL_EXIT       = 7u,  /* M : syscall  sev debug */
    EVENT_PAGE_FAULT         = 8u,  /* M : memory   sev warn  */
    EVENT_PMM_ALLOC          = 9u,  /* M : memory   sev info  */
    EVENT_PMM_FREE          = 10u,  /* M : memory   sev info  */
    EVENT_HEAP_ALLOC        = 11u,  /* M : memory   sev debug */
    EVENT_HEAP_FREE         = 12u,  /* M : memory   sev debug */
    EVENT_TIMER_TICK        = 13u,  /* M : timer    sev debug */
    EVENT_INTERRUPT         = 14u,  /* M : interrupt sev debug*/
    EVENT_TRANSPORT_OVERFLOW= 15u   /* M : transport sev warn */
};

/*
 * The packed, serialized event envelope.
 *
 * Visual Studio / MSVC packing is not used; this targets i686-elf-gcc
 * with __attribute__((packed)) so the struct matches the wire layout.
 */
typedef struct __attribute__((packed)) event_envelope
{
    uint8_t  version;
    uint8_t  flags;
    uint8_t  cpu;
    uint8_t  module;
    uint8_t  severity;
    uint8_t  reserved;
    uint32_t timestamp;
    uint32_t sequence;
    uint32_t event_id;
    uint32_t pid;
    uint32_t arg0;
    uint32_t arg1;
    uint32_t arg2;
    uint32_t related_id;
} event_envelope_t;

#endif /* VISUALOS_EVENT_TYPES_H */
