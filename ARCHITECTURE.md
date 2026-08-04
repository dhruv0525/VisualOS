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
Drivers
├── VGA Console
└── Panic Handler
```

---

# Implemented Components

## Boot

- Multiboot2
- GRUB
- Linker Script
- Kernel Entry

## Drivers

- VGA Text Console

## Diagnostics

- Kernel Panic

---

# Planned Components

- Interrupt Manager
- Physical Memory Manager
- Virtual Memory Manager
- Heap Allocator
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