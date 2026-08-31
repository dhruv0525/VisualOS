/* SPDX-License-Identifier: MIT
 *
 * VisualOS - session_manifest.ts
 *
 * Purpose:
 *   Defines and manages session metadata.
 *
 * Responsibility:
 *   Tracks kernel version, start time, event count, duration.
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 *
 * Related GitHub Issue:
 *   TODO: link issue (e.g. #123)
 *
 * Dependencies:
 *   - bridge/session/session_types.ts
 *
 * Author:
 *   TBD
 */

import {
  createSessionManifest,
  type SessionManifest,
} from "../session/session_types";

/**
 * Builds a final SessionManifest for a completed recording given the
 * observed event sequence range and event count.
 */
export function finalizeManifest(
  startedAtMs: number,
  endedAtMs: number,
  eventCount: number,
  firstEventSeq: number | null,
  lastEventSeq: number | null,
  metadata: Record<string, unknown>,
): SessionManifest {
  return createSessionManifest({
    startedAtMs,
    endedAtMs,
    eventCount,
    firstEventSeq: firstEventSeq === null ? 0 : firstEventSeq,
    lastEventSeq: lastEventSeq === null ? 0 : lastEventSeq,
    metadata,
  });
}

/** JSON-serializable representation of a manifest. */
export function serializeManifest(manifest: SessionManifest): string {
  return JSON.stringify(manifest, null, 2);
}

/** Parses a manifest from JSON, throwing if the format is unsupported. */
export function parseManifest(json: string): SessionManifest {
  const parsed = JSON.parse(json) as SessionManifest;
  if (parsed.format !== "visualos-session" || parsed.version !== 1) {
    throw new Error(
      `unsupported session format/version: ${parsed.format}/${parsed.version}`,
    );
  }
  return parsed;
}

/** Simple human-readable summary line for CLI/status display. */
export function summarizeManifest(manifest: SessionManifest): string {
  const durationMs = Math.max(0, manifest.endedAtMs - manifest.startedAtMs);
  return (
    `session: ${manifest.eventCount} events, range seq ` +
    `${manifest.firstEventSeq}..${manifest.lastEventSeq}, ` +
    `${durationMs} ms, runs=${manifest.runs.length}`
  );
}
