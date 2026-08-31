/* SPDX-License-Identifier: MIT
 *
 * VisualOS - event_decoder.ts
 *
 * Purpose:
 *   Streaming decoder for kernel event frames.
 *
 * Responsibility:
 *   Consumes a raw serial byte stream (which interleaves kprintf
 *   diagnostics with binary event frames) and emits well-formed
 *   KernelEvent objects. Validates magic, length and checksum, resyncs
 *   when damaged, tracks sequence for loss/order detection, and reports
 *   truncation/malformed-input diagnostics without throwing on a partial
 *   frame.
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 */

import {
  EVENT_CHECKSUM_SIZE,
  EVENT_ENVELOPE_SIZE,
  EVENT_FRAME_PREFIX_SIZE,
  EVENT_FRAME_SIZE,
  EVENT_MAGIC_BYTE0,
  EVENT_MAGIC_BYTE1,
  EVENT_PROTOCOL_VERSION,
  checksumEnvelope,
  decodeEnvelope,
  type KernelEvent,
} from "../protocol/event_schema";

/** A single parse result produced by one feed() call. */
export interface DecodeResult {
  /** Events decoded from the input chunk. */
  events: KernelEvent[];
  /** Non-fatal diagnostics (damaged frames, truncation, gaps). */
  warnings: string[];
}

/** Internal parser states. */
enum State {
  /** Scanning for the two magic bytes. */
  SEEK_MAGIC,
  /** Expecting the 2-byte length field. */
  LENGTH,
  /** Expecting the header (prefix) to complete. */
  HEADER,
  /** Collecting the envelope payload + checksum. */
  BODY,
}

/**
 * Decodes a self-contained buffer that may contain zero or more full
 * frames plus surrounding diagnostic text. Retained partial bytes are
 * carried across calls, so the caller may feed arbitrarily sized chunks.
 */
export class EventDecoder {
  private buffer: number[] = [];
  private lastSequence = -1;
  private haveSequence = false;

  /** Resets decoder state (clears any partial frame and gap tracking). */
  reset(): void {
    this.buffer = [];
    this.lastSequence = -1;
    this.haveSequence = false;
  }

  /**
   * Feeds raw bytes and returns all complete events found, plus any
   * warnings. A trailing partial frame is retained for the next feed.
   */
  feed(input: Uint8Array): DecodeResult {
    const events: KernelEvent[] = [];
    const warnings: string[] = [];

    for (let i = 0; i < input.length; i++) {
      this.buffer.push(input[i]);
    }

    this.parse(events, warnings);

    return { events, warnings };
  }

  /** Number of bytes currently buffered awaiting a complete frame. */
  buffered(): number {
    return this.buffer.length;
  }

  /**
   * Drains any remaining buffered bytes at end-of-stream. Only bytes that
   * look like the start of a partial frame (a magic prefix or a single
   * leading magic byte) are reported as a truncation; leftover plain
   * diagnostics are dropped silently.
   */
  finish(): string[] {
    const warnings: string[] = [];
    if (this.buffer.length > 0) {
      const looksLikePartial =
        this.buffer[0] === EVENT_MAGIC_BYTE0 &&
        (this.buffer[1] === EVENT_MAGIC_BYTE1 || this.buffer.length === 1);
      if (looksLikePartial) {
        warnings.push(
          `end of stream with ${this.buffer.length} trailing byte(s) (truncated frame)`,
        );
      }
      this.buffer = [];
    }
    return warnings;
  }

  private parse(events: KernelEvent[], warnings: string[]): void {
    while (this.buffer.length >= EVENT_FRAME_SIZE) {
      // Look for the magic prefix.
      const start = this.indexOfMagic();
      if (start < 0) {
        // No complete magic prefix present. Keep at most a trailing lone
        // 0x4B (it may be the start of a magic pair split across feeds);
        // everything else is diagnostic text.
        const keep = this.buffer.length > 0 && this.buffer[this.buffer.length - 1] === EVENT_MAGIC_BYTE0
          ? 1
          : 0;
        this.buffer.splice(0, this.buffer.length - keep);
        break;
      }
      if (start > 0) {
        // Skip leading non-magic bytes (diagnostics / resync).
        this.buffer.splice(0, start);
      }

      // We now have at least EVENT_FRAME_SIZE bytes starting at magic.
      const len =
        (this.buffer[2] | (this.buffer[3] << 8)) & 0xffff;
      if (len !== EVENT_ENVELOPE_SIZE) {
        warnings.push(
          `frame length ${len} != expected ${EVENT_ENVELOPE_SIZE}; "KE" was likely diagnostic text`,
        );
        this.buffer.shift(); // drop one byte and resync
        continue;
      }

      const expected = EVENT_FRAME_PREFIX_SIZE + len + EVENT_CHECKSUM_SIZE;
      if (this.buffer.length < expected) {
        // Truncated frame: hold the bytes and wait for more input.
        break;
      }

      const frame = new Uint8Array(this.buffer.slice(0, expected));
      const payload = frame.subarray(
        EVENT_FRAME_PREFIX_SIZE,
        EVENT_FRAME_PREFIX_SIZE + EVENT_ENVELOPE_SIZE,
      );
      const packetChecksum = frame[expected - 1];
      const calcChecksum = checksumEnvelope(payload);

      this.buffer.splice(0, expected);

      if (packetChecksum !== calcChecksum) {
        warnings.push(
          `checksum mismatch (got 0x${packetChecksum.toString(16)}, expected 0x${calcChecksum.toString(16)}); dropping damaged frame`,
        );
        continue;
      }

      try {
        const ev = decodeEnvelope(payload);

        if (ev.version !== EVENT_PROTOCOL_VERSION) {
          warnings.push(
            `unexpected protocol version ${ev.version} (expected ${EVENT_PROTOCOL_VERSION})`,
          );
        }

        // Sequence gap / ordering detection for loss observability.
        // Expected next wraps at 32-bit (the kernel sequence is a u32).
        if (this.haveSequence && this.lastSequence >= 0) {
          const expectedNext = (this.lastSequence + 1) >>> 0;
          if (ev.sequence !== expectedNext) {
            warnings.push(
              `sequence gap: expected ${expectedNext}, observed ${ev.sequence} (${Math.abs(ev.sequence - expectedNext)} frame(s) lost)`,
            );
          }
        }
        this.haveSequence = true;
        this.lastSequence = ev.sequence;

        events.push(ev);
      } catch (e) {
        warnings.push(
          `failed to decode frame: ${e instanceof Error ? e.message : String(e)}`,
        );
      }
    }
  }

  /** Index of the next appearance of the magic prefix, or -1. */
  private indexOfMagic(): number {
    for (let i = 0; i + 1 < this.buffer.length; i++) {
      if (this.buffer[i] === EVENT_MAGIC_BYTE0 && this.buffer[i + 1] === EVENT_MAGIC_BYTE1) {
        return i;
      }
    }
    return -1;
  }
}

/** Decodes an entire byte stream into events (single-shot convenience). */
export function decodeFrames(bytes: Uint8Array): {
  events: KernelEvent[];
  warnings: string[];
} {
  const decoder = new EventDecoder();
  const result = decoder.feed(bytes);
  result.warnings.push(...decoder.finish());
  return result;
}
