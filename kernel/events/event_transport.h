/* SPDX-License-Identifier: MIT
 *
 * VisualOS - event_transport.h
 *
 * Purpose:
 *   Declares the bounded ring-buffer event transport API.
 *
 * Responsibility:
 *   Buffers serialized event frames in a bounded, lock-free ring buffer
 *   and drains them to serial for host-side Bridge consumption. Emission
 *   never blocks, never allocates, and never recurses; draining offers
 *   both a non-blocking (interrupt-safe) and a blocking (normal-context)
 *   path.
 *
 * Milestone:
 *   M6 - Event Transport, Bridge Integration, Recording
 */

#ifndef VISUALOS_EVENT_TRANSPORT_H
#define VISUALOS_EVENT_TRANSPORT_H

#include <stdint.h>

#include "../events/event_types.h"

/*
 * Initializes the transport ring buffer and internal counters.
 *
 * Must be called once before any emit. Safe to call before interrupts
 * are enabled.
 */
void event_transport_initialize(void);

/*
 * Submits a serialized envelope to the ring buffer.
 *
 * The transport prepends the frame prefix (magic + length), appends the
 * XOR checksum, and buffers the complete frame. If the frame does not
 * fit in the free space the producer policy is "drop newest": the frame
 * is rejected (not copied) and the drop counter is incremented. Never
 * blocks, allocates, or recurses.
 */
void event_transport_submit(const event_envelope_t* envelope);

/*
 * Non-blocking drain. Transfers as many buffered bytes to the serial
 * UART as the transmitter is immediately ready to accept, then returns.
 *
 * Safe to call from interrupt context.
 */
void event_transport_drain_nonblocking(void);

/*
 * Blocking drain. Transfers every buffered byte to the serial UART,
 * stalling on the transmitter as needed.
 *
 * Intended for normal (non-interrupt) context such as the idle loop.
 */
void event_transport_drain_all(void);

/*
 * Number of frames dropped by the producer because the ring was full.
 */
uint32_t event_transport_dropped_frames(void);

/*
 * Global frame sequence counter (monotonic, never resets within a boot).
 */
uint32_t event_transport_sequence(void);

#endif /* VISUALOS_EVENT_TRANSPORT_H */
