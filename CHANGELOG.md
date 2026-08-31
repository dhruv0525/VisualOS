# Changelog

All notable changes to VisualOS will be documented in this file.

The format follows Keep a Changelog.

---

## [Unreleased]

### Added

- Physical memory manager: Multiboot2 memory-map parsing and a bitmap
  frame allocator (`kernel/memory/pmm.{h,c}`)
- x86 paging: 4 KiB identity mapping over usable RAM and the low 1 MiB
  with CR3/CR0.PG enable (`kernel/memory/paging.{h,c}`)
- Virtual memory manager: region and anonymous mapping APIs
  (`kernel/memory/vmm.{h,c}`)
- Kernel heap: first-fit free-list `kmalloc`/`kfree` with block signing,
  splitting, and coalescing (`kernel/memory/heap.{h,c}`)
- Page fault handler: vector 14 routing with CR2 and error-bit decoding
  (`kernel/memory/page_fault.{h,c}`)
- `_kernel_start`/`_kernel_end` linker symbols and saved Multiboot2 info
  pointer (`kernel/linker.ld`, `kernel/boot/boot.asm`)
- Host-compiled unit tests with a dedicated Makefile
  (`kernel/tests/Makefile`, `kernel/tests/test_pmm.c`, `kernel/tests/test_heap.c`)
- Architecture-independent interrupt manager (kernel/interrupts)
- x86 GDT (kernel/arch/x86/gdt.c, gdt_flush.asm)
- x86 IDT (kernel/arch/x86/idt.c, idt_flush.asm)
- ISR entry stubs for all 256 vectors (kernel/arch/x86/isr_stubs.asm)
- Common ISR dispatch with exception panic path (kernel/arch/x86/isr.c)
- 8259 PIC remap/masking/EOI (kernel/arch/x86/pic.c)
- Port I/O primitives (kernel/arch/x86/io.h)
- PIT timer driver with 100 Hz tick counter (kernel/drivers/timer.c)
- Freestanding runtime library (`memcpy`/`memset`/`memmove`/`memcmp`)
- Freestanding string library (`strlen`/`strcmp`/`strcpy`/`strcat`/`strchr`/...)
- `kprintf` formatting facility (`%c`/`%s`/`%d`/`%i`/`%u`/`%x`/`%X`/`%p`/`%%`)
- UART 16550 serial driver (COM1, 115200 8N1, FIFOs enabled)
- QEMU launch script with serial redirect (`tools/qemu-run.sh`)
- Event instrumentation + transport: packed wire envelope and framing
  (`kernel/events/event_types.h`), bounded non-blocking ring-buffer
  transport with XOR checksum, sequence counter, "drop newest" overflow
  policy and synthetic `transport_overflow` events
  (`kernel/events/event_transport.{h,c}`, `kernel/events/event_emit.{h,c}`)
- Instrumentation at explicit points: boot, process create/exit,
  context switch, syscall enter/exit, page fault, PMM/heap alloc/free,
  sampled timer/interrupt (§M6 explicit-point emission)
- Non-blocking serial transmit helpers (`serial_transmit_ready`,
  `serial_write_byte_nonblocking`) used by ISR-safe event drains
- Bridge: wire schema mirroring the kernel envelope
  (`bridge/protocol/event_schema.ts`), streaming frame decoder with
  resync and sequence-gap detection (`bridge/decoder/event_decoder.ts`),
  frame encoder (`bridge/encoder/event_encoder.ts`), serial stream
  demultiplexer (`bridge/transport/serial_reader.ts`)
- Bridge recorder: append-only session writer, reader, and manifest
  (`bridge/recorder/session_{writer,reader}.ts`,
  `bridge/recorder/session_manifest.ts`, `bridge/session/session_types.ts`)
- Bridge test suite (Node `node:test`, 39 tests) plus `build`/`test`
  scripts (`bridge/package.json`)
- VGA text-mode console driver
- Kernel panic subsystem
- Multiboot2-compliant boot pipeline
- Linker script
- GRUB integration
- Bootable ISO generation
- QEMU boot support
- Top-level build system

### Changed

- Kernel boot path now initializes PMM → paging → VMM → heap before
  enabling interrupts, then verifies the heap and timer on boot.
- Kernel boot path now initializes GDT, IDT, PIC, and the PIT timer
  and verifies timer interrupts on boot.
- Kernel boot path exercises the runtime library, `kprintf`, and serial driver.
- Refactored kernel console output through the VGA driver.
- Separated the Multiboot2 header into a dedicated assembly module.
- Kernel boot now initializes the event transport, wires the event sink
  to the serial emitter, and drains recorded boot events before the
  scheduler starts; scheduler and idle loop perform non-blocking drains.
- Memory allocators (PMM, heap) emit events through an optional
  `event_sink` function-pointer hook so host unit tests compile
  allocator sources directly without a kernel-side event dependency.

### Fixed

- Correct Multiboot2 header placement.
- Boot pipeline organization.
- Heap block alignment mask cast to `uintptr_t` width (host builds).