/* SPDX-License-Identifier: MIT
 *
 * VisualOS - session_writer.ts
 *
 * Purpose:
 *   Streams incoming events to disk as they arrive.
 *
 * Responsibility:
 *   Implements append-only session recording per Addendum Section 2.
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 *
 * Related GitHub Issue:
 *   TODO: link issue (e.g. #123)
 *
 * Dependencies:
 *   - bridge/encoder/event_encoder.ts
 *   - bridge/session/session_types.ts
 *
 * Author:
 *   TBD
 */

import { encodeEventFrame } from "../encoder/event_encoder";
import { EVENT_FRAME_SIZE } from "../protocol/event_schema";
import type { KernelEvent } from "../protocol/event_schema";

/**
 * Append-only session recorder.
 *
 * Events are encoded to their wire frame (43 bytes) and appended in
 * order; the byte offset of each event is tracked so runs can be sliced
 * out of the file (see session_reader). Frames only — markers and
 * metadata are handled separately by the manifest layer.
 */
export class SessionWriter {
  /** Accumulated framebytes for the current session. */
  private readonly frames: Uint8Array[] = [];
  private byteCount = 0;
  /** Byte offset at which each event begins (parallel to events). */
  private readonly offsets: number[] = [];

  constructor(private readonly startedAtMs: number = Date.now()) {}

  /** Appends an event and returns the offset its frame starts at. */
  write(event: KernelEvent): number {
    const offset = this.byteCount;
    const frame = encodeEventFrame(event);
    this.frames.push(frame);
    this.offsets.push(offset);
    this.byteCount += frame.length;
    return offset;
  }

  /** Whether any events have been recorded. */
  isEmpty(): boolean {
    return this.offsets.length === 0;
  }

  /** Number of events recorded so far. */
  count(): number {
    return this.offsets.length;
  }

  /** Total bytes of recorded frames. */
  sizeBytes(): number {
    return this.byteCount;
  }

  /** Start (host) time for this session. */
  startedAt(): number {
    return this.startedAtMs;
  }

  /** Event offset for a recorded event index (0-based). */
  offsetOf(index: number): number {
    return this.offsets[index];
  }

  /** Concatenates all recorded frames into a single framed-byte buffer. */
  toBytes(): Uint8Array {
    const out = new Uint8Array(this.byteCount);
    let offset = 0;
    for (const frame of this.frames) {
      out.set(frame, offset);
      offset += frame.length;
    }
    return out;
  }
}

/** Number of bytes a single recorded frame occupies in the stream. */
export const SESSION_FRAME_SIZE = EVENT_FRAME_SIZE;