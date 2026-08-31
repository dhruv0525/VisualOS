# VisualOS

> An Interactive Operating System & Kernel Visualization Platform.

VisualOS is an open-source educational operating system designed to make kernel internals observable, understandable, and replayable.

Unlike traditional hobby operating systems, VisualOS is built alongside a visualization platform that records kernel events and presents them through an interactive graphical interface, allowing developers and students to observe how an operating system behaves internally.

---

# Current Status

VisualOS is in active development (Milestones M1–M6 complete; M0 kernel
foundations through M5 formed the kernel core).

## Completed

- ✅ Cross-compilation toolchain
- ✅ Multiboot2-compliant boot pipeline
- ✅ GRUB bootloader integration
- ✅ Linker script
- ✅ Bootable ISO generation
- ✅ QEMU boot support
- ✅ VGA text-mode driver
- ✅ Kernel panic subsystem
- ✅ Runtime library (memory/string helpers)
- ✅ `kprintf` formatting
- ✅ UART 16550 serial driver
- ✅ x86 GDT + IDT (256-vector interrupt table)
- ✅ ISR entry stubs and common dispatch
- ✅ 8259 PIC remap / masking / EOI
- ✅ Architecture-independent interrupt manager
- ✅ PIT timer (100 Hz tick counter)
- ✅ Physical memory manager (bitmap frame allocator + Multiboot2 memory map)
- ✅ x86 paging (4 KiB identity map over usable RAM and the low 1 MiB)
- ✅ Virtual memory manager (region and anonymous mapping APIs)
- ✅ Kernel heap (first-fit `kmalloc`/`kfree` with coalescing)
- ✅ Page fault handler (CR2/error-code diagnostics)
- ✅ Host-compiled PMM/heap unit tests (`kernel/tests/`)
- ✅ Process/thread model with kernel + user processes (`kernel/process/`)
- ✅ Context switching and round-robin scheduler (`kernel/scheduler/`)
- ✅ System call dispatch (`kernel/syscall/`) — getpid/write/exit
- ✅ ELF loader with user-mode execution (embedded user program,
  `kernel/process/elf_loader.c`)
- ✅ Kernel event instrumentation: explicit-point emission, packed wire
  envelope, bounded ring-buffer transport with checksums, sequence
  counters, and loss/overflow observability (`kernel/events/`)
- ✅ Bridge: wire protocol schema, streaming decoder, encoder, serial
  demultiplexer, session recorder/manifest, and tests
  (`bridge/`, Node `node:test`)

Current kernel boot output (VGA console and serial, selected lines):

```
VisualOS booting (M6)
runtime: strlen("VisualOS M5") = 11
GDT initialized
TSS initialized
IDT initialized
PIC initialized (IRQ0 unmasked)
Timer initialized: 100 Hz
PMM initialized: 130559 KiB usable (32412 frames free)
Paging built: 2 regions identity-mapped
Paging enabled (VGA window at 0xb8000)
Heap initialized: 1024 KiB at 0x80000000 backed by frame 0x165000
Process subsystem initialized
Scheduler initialized
Syscall interface initialized (int 0x80)
Created 2 kernel processes
Loaded user program: pid=3 entry=0x40000121 stack=0xb0000000
Created 2 user process(es)
Enabling interrupts
timer: ticks=101
...
Process A (pid=1): tick 0
Process B (pid=2): tick 1
user mode: pid=3 iter=0
user mode: pid=4 iter=2
```

Event frames (`KE`-framed binary) are interleaved with this text on the
same serial stream and decoded by the Bridge.

---

# Project Goals

VisualOS aims to become an educational operating system capable of visualizing:

- Process scheduling
- Memory allocation
- Virtual memory
- Page faults
- Context switching
- Interrupt handling
- System calls
- File system operations
- IPC
- Event timelines
- Complete kernel replay sessions

---

# Repository Structure

```
kernel/
    Bootloader
    Drivers
    Memory Manager
    Scheduler
    Filesystem
    Syscalls
    Diagnostics

bridge/
    Event Encoder
    Session Recorder
    Metrics
    Transport

visualizer/
    React + TypeScript UI
    Timeline
    Animations
    Learning Mode
```

---

# Build

Build the project:

```bash
./tools/build.sh
```

Run in QEMU (serial redirected to stdout):

```bash
qemu-system-i386 -cdrom build/VisualOS.iso -serial stdio
```

or use the included script:

```bash
./tools/qemu-run.sh
```

---

# Documentation

- Architecture: `ARCHITECTURE.md`
- Roadmap: `ROADMAP.md`
- Changelog: `CHANGELOG.md`
- Contributing: `CONTRIBUTING.md`
- Code of Conduct: `CODE_OF_CONDUCT.md`
- Security: `SECURITY.md`

Detailed architecture and protocol documents are available in:

```
docs/architecture/
```

---

# Current Milestones

| Milestone | Status |
|-----------|--------|
| M0-A1 Toolchain Setup | ✅ |
| M0-A2 Boot Pipeline | ✅ |
| M0-A3 VGA Console Driver | ✅ |
| M1 Panic Subsystem | ✅ |
| M1 Runtime Library + printf | ✅ |
| M1 Serial Driver | ✅ |
| M2 Interrupts + Timer | ✅ |
| M3 Memory Management | ✅ |
| M4 Scheduler + Processes | ✅ |
| M5 System Calls + ELF Loader | ✅ |
| M6 Event Transport + Bridge Integration + Recording | ✅ |
| M7 Visualizer MVP, Replay Engine, Interactive Timeline | ⏳ planned |

---

# License

Licensed under the [MIT License](LICENSE).

---

# Contact & Support

- Maintainer: Dhruv Thakor ([`dhruv0525`](https://github.com/dhruv0525))
- Repository: <https://github.com/dhruv0525/VisualOS>
- For security issues, see the [Security Policy](SECURITY.md).