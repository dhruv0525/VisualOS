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
serial port. The serial port is the future transport path for the Bridge.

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

## Diagnostics

- Kernel Panic

---

# Planned Components

- Scheduler
- Processes
- System Calls
- Event Recorder
- Filesystem
- Visualizer Bridge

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