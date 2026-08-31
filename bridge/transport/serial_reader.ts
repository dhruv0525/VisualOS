/* SPDX-License-Identifier: MIT
 *
 * VisualOS - serial_reader.ts
 *
 * Purpose:
 *   Ingests a raw serial byte stream and demultiplexes it.
 *
 * Responsibility:
 *   Streams bytes from a source, separates binary kernel event frames
 *   from human-readable diagnostic text, and hands the events to the
 *   decoder. Keeps a streaming EventDecoder so frames split across chunk
 *   boundaries are reassembled correctly.
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 */

import { EventDecoder } from "../decoder/event_decoder";
import { encodeEventFrame } from "../encoder/event_encoder";
import type { KernelEvent } from "../protocol/event_schema";

/** Result of demultiplexing one chunk of raw bytes. */
export interface DemuxResult {
  events: KernelEvent[];
  /** Human-readable diagnostics (bytes outside event frames). */
  diagnostics: string;
  warnings: string[];
}

/**
 * Streaming demultiplexer for the kernel serial stream.
 *
 * Feed raw bytes with `push()` and read back the decoded events plus any
 * diagnostic text. Call `end()` when the stream closes to surface a
 * trailing truncated frame as a warning.
 */
export class SerialReader {
  private decoder: EventDecoder;
  /** Decoded events awaiting collection by the caller. */
  private readonly events: KernelEvent[] = [];
  /** Diagnostic text accumulated since the last clear. */
  private diagnosticsBuffer: string[] = [];
  private readonly warnings: string[] = [];

  constructor() {
    this.decoder = new EventDecoder();
  }

  /**
   * Feeds a chunk of raw serial bytes. Returns the events and diagnostic
   * text parsed from this chunk (cumulative state is kept internally).
   */
  push(bytes: Uint8Array): DemuxResult {
    const result = this.decoder.feed(bytes);

    this.events.push(...result.events);
    this.warnings.push(...result.warnings);

    return {
      events: result.events,
      diagnostics: decodeDiagnostics(bytes, result.events),
      warnings: result.warnings,
    };
  }

  /**
   * Notifies the reader that the stream has ended. Returns the trailing
   * (truncated) frame warning, if any, so callers can detect a cut-off
   * stream.
   */
  end(): string[] {
    const trailing = this.decoder.finish();
    return trailing;
  }

  /** All events decoded so far. */
  decodedEvents(): KernelEvent[] {
    return [...this.events];
  }

  /** All warnings accumulated so far (damaged frames, gaps, truncation). */
  allWarnings(): string[] {
    return [...this.warnings];
  }

  /**
   * Decodes a complete byte buffer (diagnostics + frames) in one call and
   * returns the events along with the decoded diagnostic text. Provided
   * as a convenience for offline analysis of a captured serial log.
   */
  static demux(bytes: Uint8Array): DemuxResult & { warnings: string[] } {
    const reader = new SerialReader();
    const result = reader.push(bytes);
    result.warnings.push(...reader.end());
    const diagnostics = decodeDiagnostics(bytes, result.events);
    return { ...result, diagnostics };
  }

  /**
   * Convenience returning the diagnostics for a given buffer.
   */
  static diagnosticsOf(bytes: Uint8Array, events: KernelEvent[]): string {
    return decodeDiagnostics(bytes, events);
  }
}

/**
 * Reconstructs the human-readable diagnostic text from a raw byte buffer
 * by removing the byte ranges occupied by the given decoded frames.
 *
 * Each decoded event's exact 43-byte frame is located in the raw stream
 * (in order) and carved out; the remaining bytes are interpreted as
 * diagnostic text (printable ASCII runs, CR/LF) with stray binary bytes
 * dropped. This keeps frame bytes — e.g. the printable magic "KE" — out
 * of the diagnostic output.
 */
export function decodeDiagnostics(
  bytes: Uint8Array,
  events: KernelEvent[],
): string {
  let text = "";
  let cursor = 0;

  for (const ev of events) {
    const frame = encodeEventFrame(ev);
    const start = indexOfSubarray(bytes, frame, cursor);
    if (start < 0) {
      continue;
    }
    text += printableText(bytes.subarray(cursor, start));
    cursor = start + frame.length;
  }
  text += printableText(bytes.subarray(cursor));

  return text;
}

/** Returns bytes as text, keeping printable ASCII and CR/LF only. */
function printableText(bytes: Uint8Array): string {
  let out = "";
  for (let i = 0; i < bytes.length; i++) {
    const b = bytes[i];
    if (b === 0x0a || b === 0x0d || (b >= 0x20 && b < 0x7f)) {
      out += String.fromCharCode(b);
    }
  }
  return out;
}

/** Finds `needle` in `haystack` at or after `from`. Returns -1 if absent. */
function indexOfSubarray(
  haystack: Uint8Array,
  needle: Uint8Array,
  from: number,
): number {
  if (needle.length === 0) return from;
  const lastPossible = haystack.length - needle.length;
  for (let i = from; i <= lastPossible; i++) {
    let match = true;
    for (let j = 0; j < needle.length; j++) {
      if (haystack[i + j] !== needle[j]) {
        match = false;
        break;
      }
    }
    if (match) return i;
  }
  return -1;
}
