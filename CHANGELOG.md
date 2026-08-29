# Changelog

All notable changes to VisualOS will be documented in this file.

The format follows Keep a Changelog.

---

## [Unreleased]

### Added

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

- Kernel boot path now exercises the runtime library, `kprintf`, and serial driver.
- Refactored kernel console output through the VGA driver.
- Separated the Multiboot2 header into a dedicated assembly module.

### Fixed

- Correct Multiboot2 header placement.
- Boot pipeline organization.