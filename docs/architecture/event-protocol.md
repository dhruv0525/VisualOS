# Event Protocol

## Purpose

Documents the finalized kernel-to-host wire protocol (framing, encoding,
versioning) that the kernel transport emits and the Bridge decodes.
Authored from the authoritative definitions in
`kernel/events/event_types.h` (this header is the source of truth; the
Bridge mirrors its constants in `bridge/protocol/event_schema.ts`, kept
in sync manually).

## Framing

An event frame on the wire is:

```
MAGIC(2) + LEN(2) + ENVELOPE(38) + CHK(1)   =  43 bytes total
```

| Field     | Size | Byte offset | Value                                                       |
|-----------|------|-------------|-------------------------------------------------------------|
| MAGIC     | 2    | 0           | `0x4B 0x45` (`'K' 'E'`) start-of-frame marker                |
| LEN       | 2    | 2           | uint16 little-endian payload byte count (`EVENT_ENVELOPE_SIZE`) |
| ENVELOPE  | 38   | 4           | the packed event envelope (see below)                        |
| CHK       | 1    | 42          | XOR checksum over the 38 envelope bytes                      |

Little-endian throughout (x86 native). The frame is fixed-size so the
kernel can build and emit it with no dynamic allocation, and the Bridge
can decode it deterministically. Diagnostic (`kprintf`) text on the same
serial line that happens to contain `KE` is rejected by the length and
checksum checks, keeping the decoder synchronized.

## Event Envelope Field Reference

```
            0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F
      +-----+--+--+--+--+--+-----------+-----------------+
   0  | ver |fl|cp|mo|se|rs| timestamp (u32 LE)          |
      +-----+--+--+--+--+--+-----------+-----------------+
   8  | sequence (u32 LE)              | event_id (u32)  |
      +--------------------------------+-----------------+
  16  | pid (u32 LE)                   | arg0 (u32 LE)   |
      +--------------------------------+-----------------+
  24  | arg1 (u32 LE)                  | arg2 (u32 LE)   |
      +--------------------------------+-----------------+
  32  | related_id (u32 LE)            |
      +--------------------------------+
```

| Field      | Offset | Size | Meaning                                            |
|------------|--------|------|----------------------------------------------------|
| version    | 0      | 1    | protocol version (`1`)                             |
| flags      | 1      | 1    | `EVENT_FLAG_RELATED` (bit 0): has a related event  |
| cpu        | 2      | 1    | CPU id (single-CPU kernel always emits 0)           |
| module     | 3      | 1    | originating module (see Module Identifiers)         |
| severity   | 4      | 1    | severity (see Severities)                          |
| reserved   | 5      | 1    | reserved, must be 0                                |
| timestamp  | 6      | 4    | monotonic timer tick count at emission             |
| sequence   | 10     | 4    | global monotonically increasing frame counter      |
| event_id   | 14     | 4    | event type (see Event Types)                       |
| pid        | 18     | 4    | owning process id (`0` if not process-scoped)      |
| arg0..2    | 22/26/30 | 4 each | event-specific payload                           |
| related_id | 34     | 4    | related event id, valid when `EVENT_FLAG_RELATED`  |

## Module Identifiers

| id | Module                |
|----|-----------------------|
| 1  | boot                  |
| 2  | interrupt             |
| 3  | memory                |
| 4  | scheduler             |
| 5  | process               |
| 6  | syscall               |
| 7  | timer                 |
| 8  | transport             |

## Severities

| id | Severity |
|----|----------|
| 0  | debug    |
| 1  | info     |
| 2  | warn     |
| 3  | error    |
| 4  | fatal    |

Ordered from most to least benign so host consumers can filter by
threshold.

## Event Types

| id | Name                | Module    | Severity | Payload (`arg0[, arg1[, arg2]]`)          |
|----|---------------------|-----------|----------|-------------------------------------------|
| 1  | `kernel_boot`       | boot      | info     | low mem, high mem, tick                    |
| 2  | `process_create`    | process   | info     | process id, kernel/user                    |
| 3  | `process_exit`      | process   | info     | process id                                   |
| 4  | `process_switch`    | scheduler | debug    | prev pid, next pid                          |
| 5  | `schedule`          | scheduler | debug    | selected pid                               |
| 6  | `syscall_enter`     | syscall   | debug    | syscall number, pid                        |
| 7  | `syscall_exit`      | syscall   | debug    | syscall number, return value, pid          |
| 8  | `page_fault`        | memory    | warn     | fault address, error bits, pid             |
| 9  | `pmm_alloc`         | memory    | info     | physical address, page count                  |
| 10 | `pmm_free`          | memory    | info     | physical address, page count                  |
| 11 | `heap_alloc`        | memory    | debug    | address, size                              |
| 12 | `heap_free`         | memory    | debug    | address, size                              |
| 13 | `timer_tick`        | timer     | debug    | tick counter                                 |
| 14 | `interrupt`         | interrupt | debug    | irq/vector, tick                             |
| 15 | `transport_overflow`| transport | warn     | cumulative dropped count                   |

## Versioning Strategy

- Protocol version is a single byte carried in every envelope.
- The version is bumped only on incompatible wire changes (layout,
  numbering, framing). Additive, backward-compatible changes (a new
  event type id) do not bump the version; unknown event ids are decoded
  as `event_N` placeholders by the Bridge.
- The Bridge validates the version on decode and surfaces a warning when
  a mismatch is observed rather than failing the stream.

## Loss and Ordering

- `sequence` is a global, monotonically increasing u32 counter wrapping at
  `2^32 - 1`. The Bridge reports a gap warning whenever a delivered frame
  is not the expected next sequence, giving observable loss detection.
- When the ring buffer cannot fit a new event, the transport applies a
  "drop newest" policy and injects a synthetic `transport_overflow` event
  (module `transport`, severity `warn`) carrying the cumulative dropped
  count in `arg0` so overflow is observable without a graceful drain.

## Bridge Mirror

The Bridge maintains a byte-for-byte mirror of the constants and
envelope layout in `bridge/protocol/event_schema.ts`, with:

- `decodeEnvelope` / `encodeEnvelope` helpers
- a streaming `EventDecoder` (`bridge/decoder/event_decoder.ts`) that
  scans for magic, validates length and checksum, resyncs on damage, and
  tracks sequence gaps
- an `encodeEventFrame` mirror encoder (`bridge/encoder/event_encoder.ts`)
  used for fixtures and round-trip verification
- `SerialReader` demultiplexing (`bridge/transport/serial_reader.ts`) to
  separate binary frames from diagnostic text on the same serial stream