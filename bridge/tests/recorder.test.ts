/* SPDX-License-Identifier: MIT
 *
 * VisualOS - recorder.test.ts
 *
 * Tests for session writer/reader round-trips and manifest handling.
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 */

import { strict as assert } from "node:assert";
import { test } from "node:test";

import { encodeEventFrame } from "../encoder/event_encoder";
import type { KernelEvent } from "../protocol/event_schema";
import { EventType } from "../protocol/event_schema";
import {
  finalizeManifest,
  parseManifest,
  serializeManifest,
  summarizeManifest,
} from "../recorder/session_manifest";
import { loadSession } from "../recorder/session_reader";
import { SessionWriter } from "../recorder/session_writer";

function ev(sequence: number, id = EventType.PROCESS_CREATE): KernelEvent {
  return {
    version: 1,
    flags: 0,
    cpu: 0,
    module: 5,
    severity: 1,
    timestamp: 100 + sequence,
    sequence,
    event_id: id,
    pid: 42,
    arg0: 1,
    arg1: 2,
    arg2: 3,
    related_id: 0,
  };
}

test("SessionWriter appends frames and tracks offsets/sizes", () => {
  const writer = new SessionWriter(5000);
  assert.equal(writer.isEmpty(), true);
  assert.equal(writer.startedAt(), 5000);

  const o1 = writer.write(ev(1));
  const o2 = writer.write(ev(2));
  assert.equal(writer.isEmpty(), false);
  assert.equal(writer.count(), 2);
  assert.equal(writer.sizeBytes(), 2 * 43);
  assert.equal(o1, 0);
  assert.equal(o2, 43);
  assert.equal(writer.offsetOf(1), 43);
  assert.equal(writer.toBytes().length, 2 * 43);
});

test("SessionWriter -> SessionReader round-trip preserves events", () => {
  const events = [ev(1, EventType.PROCESS_CREATE), ev(2, EventType.PROCESS_SWITCH), ev(3, EventType.PAGE_FAULT)];
  const writer = new SessionWriter();
  for (const e of events) writer.write(e);

  const loaded = loadSession(writer.toBytes());
  assert.equal(loaded.events.length, 3);
  assert.deepEqual(loaded.events, events);
  assert.deepEqual(loaded.warnings, []);
  assert.equal(loaded.records.length, 3);
  assert.deepEqual(
    loaded.records.map((r) => r.kind),
    ["event", "event", "event"],
  );
  assert.deepEqual(
    loaded.records.map((r) => r.offset),
    [0, 43, 86],
  );
});

test("SessionReader tolerates interleaved diagnostics", () => {
  const writer = new SessionWriter();
  for (const e of [ev(1), ev(2)]) writer.write(e);

  const text = Buffer.from("boot: multiboot2 ok\n", "utf8");
  const mixed = Buffer.concat([text, writer.toBytes(), text]);
  const loaded = loadSession(mixed);
  assert.equal(loaded.events.length, 2);
  assert.deepEqual(
    loaded.events.map((e) => e.sequence),
    [1, 2],
  );
});

test("manifest finalize/serialize/parse round-trip", () => {
  const manifest = finalizeManifest(
    1000,
    10_000,
    42,
    1,
    42,
    { kernel: "v0.6.0" },
  );
  assert.equal(manifest.format, "visualos-session");
  assert.equal(manifest.version, 1);
  assert.equal(manifest.eventCount, 42);
  assert.equal(manifest.firstEventSeq, 1);
  assert.equal(manifest.lastEventSeq, 42);

  const parsed = parseManifest(serializeManifest(manifest));
  assert.deepEqual(parsed, manifest);
});

test("parseManifest rejects unsupported formats", () => {
  assert.throws(
    () => parseManifest(JSON.stringify({ format: "other", version: 99 })),
    /unsupported session format/,
  );
});

test("summarizeManifest produces a readable line", () => {
  const manifest = finalizeManifest(1000, 2000, 7, 3, 9, {});
  assert.match(summarizeManifest(manifest), /7 events/);
  assert.match(summarizeManifest(manifest), /seq 3..9/);
});

test("SessionWriter byte output equals encoder frames", () => {
  const writer = new SessionWriter();
  const e = ev(5);
  writer.write(e);
  const direct = encodeEventFrame(e);
  const stored = writer.toBytes();
  assert.equal(stored.length, direct.length);
  assert.deepEqual(Array.from(stored), Array.from(direct));
});