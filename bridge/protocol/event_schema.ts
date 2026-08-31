/* SPDX-License-Identifier: MIT
 *
 * VisualOS - event_schema.ts
 *
 * Purpose:
 *   Declares the TypeScript-side event schema mirroring the kernel envelope.
 *
 * Responsibility:
 *   Defines the wire constants, module/severity/event identifiers, the
 *   decoded KernelEvent type, and the low-level little-endian byte
 *   helpers shared by the decoder and encoder. Kept in sync manually
 *   with kernel/events/event_types.h (this file is the authoritative
 *   transport of those constants into the host-side Bridge).
 *
 * Milestone:
 *   M6 - Protocol and Visualizer MVP
 */

/** Protocol version emitted by the kernel. */
export const EVENT_PROTOCOL_VERSION = 1;

/** Serialized envelope size in bytes (see event_types.h). */
export const EVENT_ENVELOPE_SIZE = 38;

/** Frame layout constants (see event_types.h). */
export const EVENT_MAGIC_BYTE0 = 0x4b;
export const EVENT_MAGIC_BYTE1 = 0x45;
export const EVENT_FRAME_PREFIX_SIZE = 4; // magic(2) + length(2)
export const EVENT_CHECKSUM_SIZE = 1;
export const EVENT_FRAME_SIZE =
  EVENT_FRAME_PREFIX_SIZE + EVENT_ENVELOPE_SIZE + EVENT_CHECKSUM_SIZE;

/** Reserved "no process" pid sentinel. */
export const EVENT_PID_NONE = 0;

/** Flags bit 0: the envelope carries a related event id. */
export const EVENT_FLAG_RELATED = 1 << 0;

/** Module identifiers (byte). */
export enum EventModule {
  BOOT = 1,
  INTERRUPT = 2,
  MEMORY = 3,
  SCHEDULER = 4,
  PROCESS = 5,
  SYSCALL = 6,
  TIMER = 7,
  TRANSPORT = 8,
}

/** Severity identifiers (byte). */
export enum EventSeverity {
  DEBUG = 0,
  INFO = 1,
  WARN = 2,
  ERROR = 3,
  FATAL = 4,
}

/** Event type identifiers (u32). Mirrors kernel event_type_id. */
export enum EventType {
  KERNEL_BOOT = 1,
  PROCESS_CREATE = 2,
  PROCESS_EXIT = 3,
  PROCESS_SWITCH = 4,
  SCHEDULE = 5,
  SYSCALL_ENTER = 6,
  SYSCALL_EXIT = 7,
  PAGE_FAULT = 8,
  PMM_ALLOC = 9,
  PMM_FREE = 10,
  HEAP_ALLOC = 11,
  HEAP_FREE = 12,
  TIMER_TICK = 13,
  INTERRUPT = 14,
  TRANSPORT_OVERFLOW = 15,
}

/** Human-readable names for the numeric identifiers. */
export const EVENT_MODULE_NAMES: Record<number, string> = {
  [EventModule.BOOT]: "boot",
  [EventModule.INTERRUPT]: "interrupt",
  [EventModule.MEMORY]: "memory",
  [EventModule.SCHEDULER]: "scheduler",
  [EventModule.PROCESS]: "process",
  [EventModule.SYSCALL]: "syscall",
  [EventModule.TIMER]: "timer",
  [EventModule.TRANSPORT]: "transport",
};

export const EVENT_SEVERITY_NAMES: Record<number, string> = {
  [EventSeverity.DEBUG]: "debug",
  [EventSeverity.INFO]: "info",
  [EventSeverity.WARN]: "warn",
  [EventSeverity.ERROR]: "error",
  [EventSeverity.FATAL]: "fatal",
};

export const EVENT_TYPE_NAMES: Record<number, string> = {
  [EventType.KERNEL_BOOT]: "kernel_boot",
  [EventType.PROCESS_CREATE]: "process_create",
  [EventType.PROCESS_EXIT]: "process_exit",
  [EventType.PROCESS_SWITCH]: "process_switch",
  [EventType.SCHEDULE]: "schedule",
  [EventType.SYSCALL_ENTER]: "syscall_enter",
  [EventType.SYSCALL_EXIT]: "syscall_exit",
  [EventType.PAGE_FAULT]: "page_fault",
  [EventType.PMM_ALLOC]: "pmm_alloc",
  [EventType.PMM_FREE]: "pmm_free",
  [EventType.HEAP_ALLOC]: "heap_alloc",
  [EventType.HEAP_FREE]: "heap_free",
  [EventType.TIMER_TICK]: "timer_tick",
  [EventType.INTERRUPT]: "interrupt",
  [EventType.TRANSPORT_OVERFLOW]: "transport_overflow",
};

export function moduleName(id: number): string {
  return EVENT_MODULE_NAMES[id] ?? `module_${id}`;
}

export function severityName(id: number): string {
  return EVENT_SEVERITY_NAMES[id] ?? `severity_${id}`;
}

export function eventTypeName(id: number): string {
  return EVENT_TYPE_NAMES[id] ?? `event_${id}`;
}

/**
 * The decoded representation of a kernel event envelope.
 *
 * Every field maps onto the packed wire layout of `event_envelope_t`.
 */
export interface KernelEvent {
  version: number;
  flags: number;
  cpu: number;
  module: number;
  severity: number;
  timestamp: number;
  sequence: number;
  event_id: number;
  pid: number;
  arg0: number;
  arg1: number;
  arg2: number;
  related_id: number;
}

/** Reads an unsigned 32-bit little-endian value from bytes at offset. */
export function readU32LE(bytes: Uint8Array, offset: number): number {
  return (
    (bytes[offset + 0] << 0) |
    (bytes[offset + 1] << 8) |
    (bytes[offset + 2] << 16) |
    (bytes[offset + 3] << 24)
  ) >>> 0;
}

/** Reads an unsigned 16-bit little-endian value from bytes at offset. */
export function readU16LE(bytes: Uint8Array, offset: number): number {
  return (bytes[offset + 0] | (bytes[offset + 1] << 8)) >>> 0;
}

/** Writes an unsigned 32-bit little-endian value into bytes at offset. */
export function writeU32LE(value: number, bytes: Uint8Array, offset: number): void {
  bytes[offset + 0] = value & 0xff;
  bytes[offset + 1] = (value >>> 8) & 0xff;
  bytes[offset + 2] = (value >>> 16) & 0xff;
  bytes[offset + 3] = (value >>> 24) & 0xff;
}

/** Writes an unsigned 16-bit little-endian value into bytes at offset. */
export function writeU16LE(value: number, bytes: Uint8Array, offset: number): void {
  bytes[offset + 0] = value & 0xff;
  bytes[offset + 1] = (value >>> 8) & 0xff;
}

/**
 * Decodes a KernelEvent from the 38-byte envelope (given as the raw
 * payload between the frame prefix and the checksum).
 */
export function decodeEnvelope(payload: Uint8Array): KernelEvent {
  if (payload.length < EVENT_ENVELOPE_SIZE) {
    throw new Error(
      `truncated envelope: expected ${EVENT_ENVELOPE_SIZE} bytes, got ${payload.length}`,
    );
  }

  return {
    version: payload[0],
    flags: payload[1],
    cpu: payload[2],
    module: payload[3],
    severity: payload[4],
    timestamp: readU32LE(payload, 6),
    sequence: readU32LE(payload, 10),
    event_id: readU32LE(payload, 14),
    pid: readU32LE(payload, 18),
    arg0: readU32LE(payload, 22),
    arg1: readU32LE(payload, 26),
    arg2: readU32LE(payload, 30),
    related_id: readU32LE(payload, 34),
  };
}

/**
 * Copies a decoded event back into a 38-byte packed envelope (the
 * inverse of decodeEnvelope). Exposed for symmetry with the encoder and
 * for building synthetic envelopes in tests/fixtures.
 */
export function encodeEnvelope(ev: KernelEvent, out?: Uint8Array): Uint8Array {
  const bytes = out ?? new Uint8Array(EVENT_ENVELOPE_SIZE);

  bytes[0] = ev.version & 0xff;
  bytes[1] = ev.flags & 0xff;
  bytes[2] = ev.cpu & 0xff;
  bytes[3] = ev.module & 0xff;
  bytes[4] = ev.severity & 0xff;
  bytes[5] = 0; // reserved
  writeU32LE(ev.timestamp, bytes, 6);
  writeU32LE(ev.sequence, bytes, 10);
  writeU32LE(ev.event_id, bytes, 14);
  writeU32LE(ev.pid, bytes, 18);
  writeU32LE(ev.arg0, bytes, 22);
  writeU32LE(ev.arg1, bytes, 26);
  writeU32LE(ev.arg2, bytes, 30);
  writeU32LE(ev.related_id, bytes, 34);

  return bytes;
}

/** Computes the XOR checksum that closes a frame. */
export function checksumEnvelope(payload: Uint8Array): number {
  let sum = 0;
  for (let i = 0; i < payload.length; i++) {
    sum ^= payload[i];
  }
  return sum & 0xff;
}
