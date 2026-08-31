/* SPDX-License-Identifier: MIT
 *
 * VisualOS - event_encoder.ts
 *
 * Purpose:
 *   Encodes a KernelEvent into a wire frame.
 *
 * Responsibility:
 *   Builds the framing (magic + length + envelope + XOR checksum) that
 *   the kernel transport emits, byte-for-byte compatible with the
 *   decoder. Used to produce synthetic frames for fixtures/tests and to
 *   give the host an authoritative encoder without a second on-wire
 *   format (kernel never depends on this; it is a Bridge-side tool).
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 */

import {
  EVENT_CHECKSUM_SIZE,
  EVENT_ENVELOPE_SIZE,
  EVENT_FRAME_PREFIX_SIZE,
  EVENT_FRAME_SIZE,
  EVENT_MAGIC_BYTE0,
  EVENT_MAGIC_BYTE1,
  checksumEnvelope,
  encodeEnvelope,
  writeU16LE,
  type KernelEvent,
} from "../protocol/event_schema";

/**
 * Encodes a kernel event into a complete frame as emitted on the wire.
 *
 * The returned byte array has exactly EVENT_FRAME_SIZE bytes:
 * [magic0, magic1, len_lo, len_hi, <38-byte envelope>, checksum].
 */
export function encodeEventFrame(ev: KernelEvent): Uint8Array {
  const frame = new Uint8Array(EVENT_FRAME_SIZE);

  frame[0] = EVENT_MAGIC_BYTE0;
  frame[1] = EVENT_MAGIC_BYTE1;
  writeU16LE(EVENT_ENVELOPE_SIZE, frame, 2);

  const payload = frame.subarray(
    EVENT_FRAME_PREFIX_SIZE,
    EVENT_FRAME_PREFIX_SIZE + EVENT_ENVELOPE_SIZE,
  );
  encodeEnvelope(ev, payload);

  frame[EVENT_FRAME_PREFIX_SIZE + EVENT_ENVELOPE_SIZE] =
    checksumEnvelope(payload);

  return frame;
}

/**
 * Combines a list of events into one contiguous byte stream (each event
 * is a full frame). Useful for building test fixtures and for round-trip
 * verification against the decoder.
 */
export function encodeEventStream(events: KernelEvent[]): Uint8Array {
  const length = events.length * EVENT_FRAME_SIZE;
  const stream = new Uint8Array(length);
  let offset = 0;

  for (const ev of events) {
    const frame = encodeEventFrame(ev);
    stream.set(frame, offset);
    offset += frame.length;
  }

  return stream;
}

// Re-export for callers that need the frame size when buffering.
export { EVENT_FRAME_SIZE, EVENT_CHECKSUM_SIZE };
