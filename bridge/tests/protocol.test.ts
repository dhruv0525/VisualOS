/* SPDX-License-Identifier: MIT
 *
 * VisualOS - protocol.test.ts
 *
 * Tests for the wire constants and byte-level encode/decode helpers.
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 */

import { strict as assert } from "node:assert";
import { test } from "node:test";

import {
  EVENT_CHECKSUM_SIZE,
  EVENT_ENVELOPE_SIZE,
  EVENT_FRAME_PREFIX_SIZE,
  EVENT_FRAME_SIZE,
  EVENT_MAGIC_BYTE0,
  EVENT_MAGIC_BYTE1,
  EVENT_PROTOCOL_VERSION,
  EventSeverity,
  EventType,
  checksumEnvelope,
  decodeEnvelope,
  encodeEnvelope,
  eventTypeName,
  moduleName,
  readU16LE,
  readU32LE,
  severityName,
  writeU16LE,
  writeU32LE,
} from "../protocol/event_schema";

function bob(): Uint8Array {
  return new Uint8Array([1, 2, 3, 4, 5, 6, 7, 8]);
}

test("frame size math matches the documented layout", () => {
  assert.equal(EVENT_FRAME_SIZE, 43);
  assert.equal(EVENT_FRAME_PREFIX_SIZE, 4);
  assert.equal(EVENT_ENVELOPE_SIZE, 38);
  assert.equal(EVENT_CHECKSUM_SIZE, 1);
  assert.equal(
    EVENT_FRAME_SIZE,
    EVENT_FRAME_PREFIX_SIZE + EVENT_ENVELOPE_SIZE + EVENT_CHECKSUM_SIZE,
  );
  assert.equal(EVENT_MAGIC_BYTE0, 0x4b);
  assert.equal(EVENT_MAGIC_BYTE1, 0x45);
  assert.equal(EVENT_PROTOCOL_VERSION, 1);
});

test("little-endian read/write helpers are symmetrical", () => {
  const bytes = new Uint8Array(8);
  writeU32LE(0x12345678, bytes, 0);
  assert.equal(readU32LE(bytes, 0), 0x12345678);
  assert.deepEqual(Array.from(bytes.subarray(0, 4)), [0x78, 0x56, 0x34, 0x12]);

  writeU16LE(0xbeef, bytes, 4);
  assert.equal(readU16LE(bytes, 4), 0xbeef);
  assert.deepEqual(Array.from(bytes.subarray(4, 6)), [0xef, 0xbe]);
});

test("writeU32LE masks to 32 bits", () => {
  const bytes = new Uint8Array(4);
  writeU32LE(0x1_0000_0023, bytes, 0);
  assert.equal(readU32LE(bytes, 0), 0x23);
});

test("encodeEnvelope/decodeEnvelope round-trip all fields", () => {
  const event = {
    version: 1,
    flags: 1,
    cpu: 0,
    module: 5,
    severity: 1,
    timestamp: 0xdeadbeef,
    sequence: 0x1020304,
    event_id: EventType.PROCESS_CREATE,
    pid: 42,
    arg0: 0x1,
    arg1: 0x2,
    arg2: 0x3,
    related_id: 0,
  };

  const envelope = encodeEnvelope(event);
  assert.equal(envelope.length, EVENT_ENVELOPE_SIZE);
  assert.deepEqual(decodeEnvelope(envelope), event);
});

test("checksumEnvelope XORs every payload byte", () => {
  const payload = new Uint8Array([0x4b, 0x45, 0x00, 0x26]);
  const expected = 0x4b ^ 0x45 ^ 0x00 ^ 0x26;
  assert.equal(checksumEnvelope(payload), expected);
});

test("decodeEnvelope rejects truncated envelopes", () => {
  const envelope = new Uint8Array(EVENT_ENVELOPE_SIZE - 1);
  assert.throws(() => decodeEnvelope(envelope), /truncated envelope/);
});

test("name helpers fall back to numeric placeholders", () => {
  assert.equal(moduleName(5), "process");
  assert.equal(severityName(EventSeverity.WARN), "warn");
  assert.equal(eventTypeName(EventType.TIMER_TICK), "timer_tick");
  assert.equal(moduleName(99), "module_99");
  assert.equal(eventTypeName(999), "event_999");
});