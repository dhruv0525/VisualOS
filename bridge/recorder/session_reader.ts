/* SPDX-License-Identifier: MIT
 *
 * VisualOS - session_reader.ts
 *
 * Purpose:
 *   Loads a saved session back into an event stream.
 *
 * Responsibility:
 *   Feeds the Visualizer's central event store from a recorded file.
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 *
 * Related GitHub Issue:
 *   TODO: link issue (e.g. #123)
 *
 * Dependencies:
 *   - bridge/decoder/event_decoder.ts
 *   - bridge/session/session_types.ts
 *
 * Author:
 *   TBD
 */

import { EventDecoder } from "../decoder/event_decoder";
import { EVENT_FRAME_SIZE } from "../protocol/event_schema";
import type { KernelEvent } from "../protocol/event_schema";
import type { SessionRecord } from "../session/session_types";

/** Result of loading a recorded session. */
export interface LoadedSession {
  events: KernelEvent[];
  /** Per-event records with byte offsets, in stream order. */
  records: SessionRecord[];
  warnings: string[];
}

/**
 * Reads a recorded (frame-only or interleaved) session back into an
 * event stream. Frames are decoded with the streaming decoder so the
 * reader tolerates interleaved diagnostics and any frame damage/truncation
 * present in the file.
 */
export class SessionReader {
  private readonly decoder = new EventDecoder();

  load(bytes: Uint8Array): LoadedSession {
    const result = this.decoder.feed(bytes);
    const warnings = [...result.warnings, ...this.decoder.finish()];

    // Reconstruct byte-offset records for the decoded event stream.
    // Offsets are derived from the framed layout: each event maps to a
    // fixed-size frame in the raw buffer.
    const records: SessionRecord[] = [];
    let offset = 0;
    for (const event of result.events) {
      records.push({
        offset,
        timestampMs: Date.now(),
        kind: "event",
        event,
      });
      offset += EVENT_FRAME_SIZE;
    }

    return { events: result.events, records, warnings };
  }
}

/** Loads a session file (raw bytes) into events. */
export function loadSession(bytes: Uint8Array): LoadedSession {
  return new SessionReader().load(bytes);
}