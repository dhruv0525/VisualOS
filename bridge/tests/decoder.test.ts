/* SPDX-License-Identifier: MIT
 *
 * VisualOS - decoder.test.ts
 *
 * Tests for the streaming frame decoder: chunk boundaries, resync on
 * malformed data, checksum failures, and sequence-gap detection.
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 */

import { strict as assert } from "node:assert";
import { test } from "node:test";

import { EventDecoder, decodeFrames } from "../decoder/event_decoder";
import { encodeEventFrame, encodeEventStream } from "../encoder/event_encoder";
import type { KernelEvent } from "../protocol/event_schema";

function makeEvent(sequence: number, eventId = 2): KernelEvent {
  return {
    version: 1,
    flags: 0,
    cpu: 0,
    module: 5,
    severity: 1,
    timestamp: 1000 + sequence,
    sequence,
    event_id: eventId,
    pid: 42,
    arg0: 0x1,
    arg1: 0x2,
    arg2: 0x3,
    related_id: 0,
  };
}

test("decodes a single full frame", () => {
  const frame = encodeEventFrame(makeEvent(1));
  const { events, warnings } = decodeFrames(frame);
  assert.equal(events.length, 1);
  assert.equal(events[0].sequence, 1);
  assert.equal(events[0].event_id, 2);
  assert.deepEqual(warnings, []);
});

test("decodes multiple back-to-back frames", () => {
  const stream = encodeEventStream([
    makeEvent(1, 2),
    makeEvent(2, 3),
    makeEvent(3, 4),
  ]);
  const { events, warnings } = decodeFrames(stream);
  assert.equal(events.length, 3);
  assert.deepEqual(
    events.map((e) => e.sequence),
    [1, 2, 3],
  );
  assert.deepEqual(warnings, []);
});

test("handles frames split across every contiguous cut point", () => {
  const frame = encodeEventFrame(makeEvent(7));
  for (let split = 1; split < frame.length; split++) {
    const decoder = new EventDecoder();
    const a = decoder.feed(frame.subarray(0, split));
    assert.equal(a.events.length, 0);
    const b = decoder.feed(frame.subarray(split));
    assert.equal(b.events.length, 1);
    assert.equal(b.events[0].sequence, 7);
  }
});

test("single split point: prefix then remainder", () => {
  const frame = encodeEventFrame(makeEvent(11));
  const decoder = new EventDecoder();
  const first = decoder.feed(frame.subarray(0, 10));
  assert.equal(first.events.length, 0);
  assert.equal(first.warnings.length, 0);
  const second = decoder.feed(frame.subarray(10));
  assert.equal(second.events.length, 1);
  assert.equal(second.events[0].sequence, 11);
});

test("interleaved diagnostic text is skipped", () => {
  const frame = encodeEventFrame(makeEvent(1));
  const text = Buffer.from("VisualOS: timer verified: 501\n", "utf8");
  const mixed = Buffer.concat([text, frame, text]);
  const { events } = decodeFrames(mixed);
  assert.equal(events.length, 1);
  assert.equal(events[0].sequence, 1);
});

test("survives a spurious 0x4B 0x45 in diagnostic text", () => {
  const text = Buffer.from("KE at 0x4b45 and KE\n", "utf8");
  const frame = encodeEventFrame(makeEvent(2));
  const mixed = Buffer.concat([text, frame]);
  const { events, warnings } = decodeFrames(mixed);
  assert.equal(events.length, 1);
  assert.equal(events[0].sequence, 2);
  // The two fake prefixes generate resync warnings, but we reach the real frame.
  assert.ok(warnings.some((w) => /length/.test(w)));
});

test("truncated frame is retained across feeds and completed later", () => {
  const frame = encodeEventFrame(makeEvent(5));
  const decoder = new EventDecoder();
  const cut = frame.subarray(0, 20); // half a frame
  const r1 = decoder.feed(cut);
  assert.equal(r1.events.length, 0);
  const r2 = decoder.feed(frame.subarray(20));
  assert.equal(r2.events.length, 1);
  assert.equal(r2.events[0].sequence, 5);
});

test("end-of-stream finalize reports a truncated frame", () => {
  const frame = encodeEventFrame(makeEvent(5));
  const decoder = new EventDecoder();
  decoder.feed(frame.subarray(0, 30));
  const trailing = decoder.finish();
  assert.ok(trailing.length === 1);
  assert.match(trailing[0], /truncated frame/);
});

test("checksum corruption drops the frame and resyncs", () => {
  const frame = encodeEventFrame(makeEvent(1));
  const corrupted = new Uint8Array(frame);
  corrupted[corrupted.length - 1] ^= 0xff; // flip the checksum
  const { events, warnings } = decodeFrames(corrupted);
  assert.equal(events.length, 0);
  assert.ok(warnings.some((w) => /checksum mismatch/.test(w)));
});

test("envelope byte corruption drops the frame", () => {
  const frame = encodeEventFrame(makeEvent(1));
  const corrupted = new Uint8Array(frame);
  corrupted[10] ^= 0x01; // flip a bit inside the envelope
  const { events, warnings } = decodeFrames(corrupted);
  assert.equal(events.length, 0);
  assert.ok(warnings.some((w) => /checksum mismatch/.test(w)));
});

test("bad length field resyncs rather than consuming the frame", () => {
  const frame = encodeEventFrame(makeEvent(1));
  const bad = new Uint8Array(frame);
  bad[3] = 0xff; // length becomes 0xFF00
  const result = decodeFrames(bad);
  assert.ok(result.warnings.some((w) => /length/.test(w)));
});

test("detects sequence gaps and reports lost frames", () => {
  const stream = encodeEventStream([
    makeEvent(1),
    makeEvent(2),
    makeEvent(5), // 3 and 4 lost
  ]);
  const { events, warnings } = decodeFrames(stream);
  assert.equal(events.length, 3);
  const gap = warnings.filter((w) => /sequence gap/.test(w));
  assert.equal(gap.length, 1);
  assert.match(gap[0], /2 frame\(s\) lost/);
});

test("sequence wrap-around (u32) does not produce a false gap warning", () => {
  const stream = encodeEventStream([
    makeEvent(0xfffffffe),
    makeEvent(0xffffffff),
    makeEvent(0), // wraps to 0
  ]);
  const { warnings } = decodeFrames(stream);
  assert.ok(!warnings.some((w) => /sequence gap/.test(w)));
});

test("decoder.reset clears partial state", () => {
  const frame = encodeEventFrame(makeEvent(1));
  const decoder = new EventDecoder();
  decoder.feed(frame.subarray(0, 10));
  decoder.reset();
  const r = decoder.feed(frame);
  assert.equal(r.events.length, 1);
  assert.equal(r.events[0].sequence, 1);
});

test("lone trailing 0x4B across feeds is not dropped", () => {
  const frame = encodeEventFrame(makeEvent(1));
  const decoder = new EventDecoder();
  // Feed only the first magic byte, then the rest of the frame.
  const first = decoder.feed(frame.subarray(0, 1));
  assert.equal(first.events.length, 0);
  const second = decoder.feed(frame.subarray(1));
  assert.equal(second.events.length, 1);
  assert.equal(second.events[0].sequence, 1);
});