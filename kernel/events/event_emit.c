/* SPDX-License-Identifier: MIT
 *
 * VisualOS - event_emit.c
 *
 * Purpose:
 *   Implements the single event emission entry point.
 *
 * Responsibility:
 *   Constructs the packed event envelope (ID, timestamp, CPU, module,
 *   severity, pid, related event) and hands it to the transport. This is
 *   the only gateway between kernel subsystems and the event stream.
 *
 * Milestone:
 *   M6 - Event Transport, Bridge Integration, Recording
 */

#include "event_emit.h"

#include <stddef.h>
#include <stdint.h>

#include "../drivers/timer.h"
#include "../events/event_transport.h"

/*
 * Strong definition of the global event sink. pmm.c/heap.c provide weak
 * NULL storage so host-only builds link without this subsystem; the
 * kernel binds this to emit_event during boot (see kernel.c).
 */
event_sink_fn event_sink = NULL;

void emit_event(
    uint8_t module,
    uint8_t severity,
    uint32_t event_id,
    uint32_t pid,
    uint32_t arg0,
    uint32_t arg1,
    uint32_t arg2,
    uint32_t related_id)
{
    event_envelope_t env;

    env.version = EVENT_PROTOCOL_VERSION;
    env.flags = 0u;
    env.cpu = 0u;
    env.module = module;
    env.severity = severity;
    env.reserved = 0u;
    env.timestamp = timer_ticks();
    env.sequence = event_transport_sequence();
    env.event_id = event_id;
    env.pid = pid;
    env.arg0 = arg0;
    env.arg1 = arg1;
    env.arg2 = arg2;
    env.related_id = related_id;

    event_transport_submit(&env);
}
