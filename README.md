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

Current kernel output (VGA console and serial):

```
VisualOS booting (M3)
runtime: strlen("VisualOS M3") = 11
GDT initialized
IDT initialized
PIC initialized (IRQ0 unmasked)
Timer initialized: 100 Hz
PMM initialized: 130559 KiB usable (32438 frames free)
Paging built: 2 regions identity-mapped
Paging enabled (VGA window at 0xb8000)
Heap initialized: 1024 KiB at 0x80000000 backed by frame 0x14b000
Enabling interrupts
timer: ticks=101
timer: ticks=201
timer: ticks=301
timer: ticks=401
timer: ticks=501
Heap verified: kmalloc/kfree 8 blocks (1048576 bytes free)
Memory verified: 32148 frames free after heap
Timer verified: 501 total ticks
System idle
```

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

Detailed architecture documents are available in:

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

---

# License

Licensed under the MIT License.