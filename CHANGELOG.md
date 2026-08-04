# Changelog

All notable changes to VisualOS will be documented in this file.

The format follows Keep a Changelog.

---

## [Unreleased]

### Added

- VGA text-mode console driver
- Kernel panic subsystem
- Multiboot2-compliant boot pipeline
- Linker script
- GRUB integration
- Bootable ISO generation
- QEMU boot support
- Top-level build system

### Changed

- Refactored kernel console output through the VGA driver.
- Separated the Multiboot2 header into a dedicated assembly module.

### Fixed

- Correct Multiboot2 header placement.
- Boot pipeline organization.