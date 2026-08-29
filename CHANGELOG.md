# Changelog

All notable changes to VisualOS will be documented in this file.

The format follows Keep a Changelog.

---

## [Unreleased]

### Added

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
- VGA text-mode console driver
- Kernel panic subsystem
- Multiboot2-compliant boot pipeline
- Linker script
- GRUB integration
- Bootable ISO generation
- QEMU boot support
- Top-level build system

### Changed

- Kernel boot path now initializes GDT, IDT, PIC, and the PIT timer
  and verifies timer interrupts on boot.
- Kernel boot path exercises the runtime library, `kprintf`, and serial driver.
- Refactored kernel console output through the VGA driver.
- Separated the Multiboot2 header into a dedicated assembly module.

### Fixed

- Correct Multiboot2 header placement.
- Boot pipeline organization.

### Fixed

- Correct Multiboot2 header placement.
- Boot pipeline organization.