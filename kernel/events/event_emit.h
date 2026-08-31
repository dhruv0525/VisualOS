/* SPDX-License-Identifier: MIT
 *
 * VisualOS - event_emit.h
 *
 * Purpose:
 *   Declares the single event emission entry point used by every kernel
 *   subsystem.
 *
 * Responsibility:
 *   Exposes emit_event(), the only API subsystems call to construct and
 *   submit an event envelope to the transport.
 *
 * Milestone:
 *   M6 - Event Transport, Bridge Integration, Recording
 */

#ifndef VISUALOS_EVENT_EMIT_H
#define VISUALOS_EVENT_EMIT_H

#include <stdint.h>

#include "../events/event_types.h"

/*
 * Emits one event.
 *
 *   module    - originating module (event_module_id)
 *   severity  - severity (event_severity)
 *   event_id  - event type (event_type_id)
 *   pid       - owning process id, or EVENT_PID_NONE
 *   arg0/1/2  - event-specific payload words
 *   related_id- related event id, or 0 when none
 *
 * Takes the current timer tick as the timestamp and assigns the next
 * transport sequence number. Never blocks, allocates, or recurses; safe
 * to call from interrupt context.
 */
void emit_event(
    uint8_t module,
    uint8_t severity,
    uint32_t event_id,
    uint32_t pid,
    uint32_t arg0,
    uint32_t arg1,
    uint32_t arg2,
    uint32_t related_id);

/*
 * Event sink signature. A module that cannot depend on the events
 * subsystem (e.g. pmm.c/heap.c) routes emission through the `event_sink`
 * function pointer instead of calling emit_event directly.
 */
typedef void (*event_sink_fn)(
    uint8_t module,
    uint8_t severity,
    uint32_t event_id,
    uint32_t pid,
    uint32_t arg0,
    uint32_t arg1,
    uint32_t arg2,
    uint32_t related_id);

/*
 * Global event sink. The kernel binds this to emit_event during boot; the
 * host-compiled memory modules (kernel/tests) provide a weak NULL storage
 * so they link without the events subsystem and no-op when it is absent.
 */
extern event_sink_fn event_sink;

#endif /* VISUALOS_EVENT_EMIT_H */
