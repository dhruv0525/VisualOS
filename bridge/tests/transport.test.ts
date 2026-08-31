/* SPDX-License-Identifier: MIT
 *
 * VisualOS - transport.test.ts
 *
 * Tests for the serial stream demultiplexer (events vs diagnostics).
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 */

import { strict as assert } from "node:assert";
import { test } from "node:test";

import { encodeEventFrame } from "../encoder/event_encoder";
import type { KernelEvent } from "../protocol/event_schema";
import {
  SerialReader,
  decodeDiagnostics,
} from "../transport/serial_reader";

function ev(sequence: number): KernelEvent {
  return {
    version: 1,
    flags: 0,
    cpu: 0,
    module: 5,
    severity: 1,
    timestamp: 100 + sequence,
    sequence,
    event_id: 2,
    pid: 42,
    arg0: 1,
    arg1: 2,
    arg2: 3,
    related_id: 0,
  };
}

test("SerialReader demuxes events and diagnostics separately", () => {
  const frame = encodeEventFrame(ev(1));
  const text = Buffer.from("Timer verified: 501\n", "utf8");
  const mixed = Buffer.concat([text, frame, text]);

  const result = SerialReader.demux(mixed);
  assert.equal(result.events.length, 1);
  assert.equal(result.events[0].sequence, 1);
  assert.ok(result.diagnostics.includes("Timer verified: 501"));
  assert.deepEqual(result.warnings, []);
});

test("SerialReader.push accumulates across chunks without losing events", () => {
  const reader = new SerialReader();
  const frame = encodeEventFrame(ev(1));

  const r1 = reader.push(frame.subarray(0, 12));
  assert.equal(r1.events.length, 0);
  assert.equal(reader.decodedEvents().length, 0);

  const r2 = reader.push(frame.subarray(12));
  assert.equal(r2.events.length, 1);
  assert.equal(reader.decodedEvents().length, 1);
  assert.equal(reader.allWarnings().length, 0);
});

test("SerialReader.end surfaces trailing truncated frames", () => {
  const frame = encodeEventFrame(ev(1));
  const reader = new SerialReader();
  reader.push(frame.subarray(0, 20));
  const trailing = reader.end();
  assert.equal(trailing.length, 1);
  assert.match(trailing[0], /truncated frame/);
});

test("SerialReader flags sequence gaps as warnings", () => {
  const reader = new SerialReader();
  reader.push(encodeEventFrame(ev(1)));
  reader.push(encodeEventFrame(ev(4)));
  const warnings = reader.allWarnings();
  assert.ok(warnings.some((w) => /sequence gap/.test(w)));
  assert.match(warnings.join("\n"), /2 frame\(s\) lost/);
});

test("decodeDiagnostics extracts printable ASCII only", () => {
  const frame = encodeEventFrame(ev(1));
  const text = Buffer.from("line1\nline2\r", "utf8");
  const mixed = Buffer.concat([text, frame]);
  const events = SerialReader.demux(mixed).events;
  const diagnostics = decodeDiagnostics(mixed, events);
  assert.ok(diagnostics.includes("line1"));
  assert.ok(diagnostics.includes("line2"));
  // Frame bytes (including the printable "KE" magic) must not leak through.
  assert.ok(!diagnostics.includes("KE"));
});

test("SerialReader handles a fully-empty stream", () => {
  const reader = new SerialReader();
  const r = reader.push(new Uint8Array(0));
  assert.equal(r.events.length, 0);
  assert.equal(r.diagnostics, "");
  assert.equal(reader.allWarnings().length, 0);
});