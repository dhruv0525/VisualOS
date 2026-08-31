/* SPDX-License-Identifier: MIT
 *
 * VisualOS - encoder.test.ts
 *
 * Tests for the wire-frame encoder and its symmetry with the decoder.
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 */

import { strict as assert } from "node:assert";
import { test } from "node:test";

import { EventDecoder } from "../decoder/event_decoder";
import { encodeEventFrame, encodeEventStream } from "../encoder/event_encoder";
import {
  EVENT_ENVELOPE_SIZE,
  EVENT_FRAME_SIZE,
  EVENT_MAGIC_BYTE0,
  EVENT_MAGIC_BYTE1,
  EventType,
} from "../protocol/event_schema";
import type { KernelEvent } from "../protocol/event_schema";

function sampleEvent(sequence = 1): KernelEvent {
  return {
    version: 1,
    flags: 1,
    cpu: 0,
    module: 5,
    severity: 2,
    timestamp: 0x11223344,
    sequence,
    event_id: EventType.PROCESS_CREATE,
    pid: 7,
    arg0: 0xabcdef01,
    arg1: 0x0,
    arg2: 0x1,
    related_id: 13,
  };
}

test("encodeEventFrame produces a 43-byte frame with correct layout", () => {
  const frame = encodeEventFrame(sampleEvent());
  assert.equal(frame.length, EVENT_FRAME_SIZE);
  assert.equal(frame[0], EVENT_MAGIC_BYTE0);
  assert.equal(frame[1], EVENT_MAGIC_BYTE1);
  assert.equal(frame[2], EVENT_ENVELOPE_SIZE & 0xff);
  assert.equal(frame[3], (EVENT_ENVELOPE_SIZE >> 8) & 0xff);
});

test("encodeEventFrame -> decodeEnvelope round-trips field-identically", () => {
  const ev = sampleEvent(42);
  const frame = encodeEventFrame(ev);
  const payload = frame.subarray(4, 4 + EVENT_ENVELOPE_SIZE);
  // Verify via the standalone envelope decoder used by the frame decoder.
  const { events } = new EventDecoder().feed(frame);
  assert.equal(events.length, 1);
  assert.deepEqual(events[0], ev);
  void payload;
});

test("encodeEventStream concatenates frames contiguously", () => {
  const events = [sampleEvent(1), sampleEvent(2), sampleEvent(3)];
  const stream = encodeEventStream(events);
  assert.equal(stream.length, events.length * EVENT_FRAME_SIZE);
  const decoded = new EventDecoder().feed(stream);
  assert.equal(decoded.events.length, 3);
  assert.deepEqual(
    decoded.events.map((e) => e.sequence),
    [1, 2, 3],
  );
});

test("frame checksum matches recomputation over the envelope", () => {
  const ev = sampleEvent(9);
  const frame = encodeEventFrame(ev);
  const payload = frame.subarray(4, 4 + EVENT_ENVELOPE_SIZE);
  let xor = 0;
  for (let i = 0; i < payload.length; i++) xor ^= payload[i];
  assert.equal(frame[EVENT_FRAME_SIZE - 1], xor & 0xff);
});