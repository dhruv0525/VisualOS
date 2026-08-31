/* SPDX-License-Identifier: MIT
 *
 * VisualOS - session_types.ts
 *
 * Purpose:
 *   Shared types for a recorded VisualOS session and its on-disk format.
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 */

import type { KernelEvent } from "../protocol/event_schema";

/** Type of an event recorded in a session stream. */
export type SessionRecordType = "event" | "marker" | "meta";

/**
 * A single entry written to a session file. Recorders write these to an
 * append-only stream that the reader replays in order.
 */
export interface SessionRecord {
  /** Monotonic offset (byte position) this record starts at in the file. */
  offset: number;
  /** Approximate host time (epoch ms) the record was recorded. */
  timestampMs: number;
  kind: SessionRecordType;
  /** Present when kind === "event". */
  event?: KernelEvent;
  /** Present when kind === "marker" (e.g. a user-settable annotation). */
  marker?: string;
  /** Present when kind === "meta" (session metadata / range tags). */
  meta?: Record<string, unknown>;
}

/** Human-readable and structural metadata for a session file. */
export interface SessionManifest {
  format: "visualos-session";
  version: 1;
  startedAtMs: number;
  endedAtMs: number;
  eventCount: number;
  firstEventSeq: number;
  lastEventSeq: number;
  /** Runs / ranges discovered while scanning the stream. */
  runs: Array<{
    startOffset: number;
    endOffset: number;
    eventCount: number;
    note?: string;
  }>;
  metadata: Record<string, unknown>;
}

/** Create a SessionManifest with sane defaults for the given session. */
export function createSessionManifest(partial: Partial<SessionManifest>): SessionManifest {
  return {
    format: "visualos-session",
    version: 1,
    startedAtMs: Date.now(),
    endedAtMs: 0,
    eventCount: 0,
    firstEventSeq: 0,
    lastEventSeq: 0,
    runs: [],
    metadata: {},
    ...partial,
  };
}
