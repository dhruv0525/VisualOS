# VisualOS Architecture

## Overview

VisualOS consists of three major components:

```
          +----------------------+
          |     Visualizer       |
          | React + TypeScript   |
          +----------▲-----------+
                     │
              Event Stream
                     │
          +----------▲-----------+
          |       Bridge         |
          | Encoding / Metrics   |
          +----------▲-----------+
                     │
             Serial Transport
                     │
          +----------▲-----------+
          |        Kernel        |
          |      VisualOS        |
          +----------------------+
```

The kernel emits runtime events.

The bridge transports, records, and decodes those events.

The visualizer presents them as interactive animations and replay sessions.

---

# Current Kernel Architecture

```
GRUB
    │
    ▼
Multiboot2 Header
    │
    ▼
boot.asm
    │
    ▼
kernel_main()
    │
    ▼
Runtime Library
├── string.h/string.c (memcpy/memset/strlen/...)
├── printf.h/printf.c (kprintf)
    │
    ▼
Memory Management (M3)
├── PMM (memory/pmm.c) — Multiboot2 mmap → bitmap frame allocator
├── Paging (memory/paging.c) — 4 KiB identity map, CR3/CR0.PG enable
├── VMM (memory/vmm.c) — region / anonymous mapping APIs
├── Heap (memory/heap.c) — first-fit kmalloc/kfree free-list
└── Page Fault (memory/page_fault.c) — vector 14 handling
    │
    ▼
x86 Interrupt Infrastructure
├── GDT (arch/x86/gdt.c + gdt_flush.asm)
├── IDT (arch/x86/idt.c + idt_flush.asm)
├── ISR stubs (arch/x86/isr_stubs.asm)
├── ISR dispatch (arch/x86/isr.c)   —  vec 14 → page fault path
├── PIC (arch/x86/pic.c)
├── Interrupt Manager (interrupts/)
    │
    ▼
Drivers
├── VGA Console
├── Serial (COM1)
├── PIT Timer
└── Panic Handler
    │
    ▼
Scheduler / Processes (M4)
├── kernel/process/process.c — kernel + user process model
├── kernel/scheduler/scheduler.c — context switch + round-robin
    │
    ▼
System Calls (M5)
├── kernel/syscall/syscall.c — syscall enter/exit dispatch
    │
    ▼
Event Instrumentation + Transport (M6)
├── kernel/events/event_types.h — packed wire envelope (authoritative)
├── kernel/events/event_transport.{h,c} — ring buffer + framing + drains
└── kernel/events/event_emit.{h,c} — emit_event / event_sink hook
```

Hardware IRQs enter through the ISR stubs, are dispatched through the
interrupt manager to registered handlers, and are acknowledged on the
PIC. CPU exceptions escalate to the panic path (vector 14 first routes
to the page fault handler, which decodes CR2 and the error bits).

Memory bootstrap order: PMM consumes the Multiboot2 memory map to build
the frame bitmap, paging identity-maps usable RAM plus the low 1 MiB and
enables paging, the VMM maps the heap region at `0x80000000` (1 MiB),
and the heap initializes over that region.

`kprintf` routes formatted diagnostics to both the VGA console and the
serial port. Instrumented events are emitted as fixed 43-byte frames
(`KE` magic + length + packed envelope + checksum) on the same serial
port. The kernel transport is a bounded ring buffer with non-blocking,
ISR-safe drains (from `scheduler_tick` and the idle loop) plus a blocking
drain at boot; overflow is reported via synthetic `transport_overflow`
events and the stream carries a u32 sequence for loss detection. The
wire format is documented in `docs/architecture/event-protocol.md`.

---

# Implemented Components

## Boot

- Multiboot2
- GRUB
- Linker Script
- Kernel Entry

## Library

- Memory/string helpers
- `kprintf`

## Interrupts (M2)

- Global Descriptor Table
- Interrupt Descriptor Table (256 vectors)
- ISR entry stubs
- Common ISR dispatch + exception panic path
- 8259 PIC remap / masking / EOI
- Architecture-independent interrupt manager
- PIT timer (100 Hz)

## Memory Management (M3)

- Physical memory manager (bitmap frame allocator, Multiboot2 mmap)
- x86 paging (4 KiB identity map over usable RAM + low 1 MiB)
- Virtual memory manager (`vmm_map_region`, `vmm_map_anon_region`, `vmm_unmap_region`, `vmm_get_mapping`)
- Kernel heap (first-fit `kmalloc`/`kfree` with block splitting + coalescing)
- Page fault handler (vector 14, CR2 + error code diagnostic)
- Host-compiled unit tests (`kernel/tests/`: `test_pmm`, `test_heap`)

## Drivers

- VGA Text Console
- UART 16550 Serial

## Scheduler / Processes (M4)

- Process model with kernel + user processes (`kernel/process/`)
- Context switching + round-robin scheduler (`kernel/scheduler/`)

## System Calls (M5)

- Syscall enter/exit dispatch (`kernel/syscall/`)

## Event Transport (M6)

- Packed wire envelope + framing (`kernel/events/event_types.h`)
- Bounded ring-buffer transport, non-blocking + blocking drains,
  sequence counting, checksums, overflow events
  (`kernel/events/event_transport.{h,c}`)
- Explicit-point instrumentation in boot/process/scheduler/syscall/
  page-fault/PMM/heap/timer (§M6)

## Bridge (M6, partial)

- Wire schema mirror (`bridge/protocol/event_schema.ts`)
- Streaming decoder with resync + sequence-gap detection
  (`bridge/decoder/event_decoder.ts`)
- Frame encoder (`bridge/encoder/event_encoder.ts`)
- Serial demultiplexer (`bridge/transport/serial_reader.ts`)
- Session recorder + manifest (`bridge/recorder/`, `bridge/session/`)

## Diagnostics

- Kernel Panic

---

# Planned Components

- Visualizer Bridge completion (metrics engine, session exporter — Milestone 7)
- Filesystem
- Visualizer MVP / replay engine / interactive timeline

---

# Detailed Documentation

See:

- `docs/architecture/overview.md`
- `docs/architecture/memory-model.md`
- `docs/architecture/scheduler-design.md`
- `docs/architecture/event-protocol.md`
- `docs/architecture/Architecture-v1.1-Addendum.md`

Architecture decisions are documented under:

```
docs/ADR/
```