# VisualOS

> An Interactive Operating System & Kernel Visualization Platform.

VisualOS is an open-source educational operating system designed to make kernel internals observable, understandable, and replayable.

Unlike traditional hobby operating systems, VisualOS is built alongside a visualization platform that records kernel events and presents them through an interactive graphical interface, allowing developers and students to observe how an operating system behaves internally.

---

# Current Status

VisualOS is currently in early kernel bring-up.

## Completed

- ✅ Cross-compilation toolchain
- ✅ Multiboot2-compliant boot pipeline
- ✅ GRUB bootloader integration
- ✅ Linker script
- ✅ Bootable ISO generation
- ✅ QEMU boot support
- ✅ VGA text-mode driver
- ✅ Kernel panic subsystem

Current kernel output:

```
VISUALOS KERNEL PANIC

Reason:
Testing panic subsystem.

System halted.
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

Run in QEMU:

```bash
qemu-system-i386 -cdrom build/VisualOS.iso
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

---

# License

Licensed under the MIT License.