#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
#
# VisualOS
#
# File: build.sh
# Purpose:
#   Build the VisualOS kernel and package it into a bootable ISO.
#
# Responsibilities:
#   - Invoke the kernel Makefile
#   - Create the ISO directory structure
#   - Copy the kernel ELF
#   - Copy GRUB configuration
#   - Generate VisualOS.iso
#
# Milestone:
#   M0-A2

set -euo pipefail

###############################################################################
# Paths
###############################################################################

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

KERNEL_DIR="${ROOT_DIR}/kernel"

BUILD_DIR="${ROOT_DIR}/build"

ISO_DIR="${BUILD_DIR}/iso"

ISO_BOOT_DIR="${ISO_DIR}/boot"

ISO_GRUB_DIR="${ISO_BOOT_DIR}/grub"

OUTPUT_ISO="${BUILD_DIR}/VisualOS.iso"

###############################################################################
# Clean previous build
###############################################################################

echo "==> Cleaning previous build..."

rm -rf "${BUILD_DIR}"

mkdir -p "${ISO_GRUB_DIR}"

###############################################################################
# Build kernel
###############################################################################

echo "==> Building kernel..."

make -C "${KERNEL_DIR}"

###############################################################################
# Copy kernel
###############################################################################

echo "==> Copying kernel..."

cp "${KERNEL_DIR}/build/kernel.elf" \
   "${ISO_BOOT_DIR}/kernel.elf"

###############################################################################
# Copy GRUB configuration
###############################################################################

echo "==> Copying GRUB configuration..."

cp "${KERNEL_DIR}/boot/grub/grub.cfg" \
   "${ISO_GRUB_DIR}/grub.cfg"

###############################################################################
# Create bootable ISO
###############################################################################

echo "==> Creating bootable ISO..."

i686-elf-grub-mkrescue \
    -o "${OUTPUT_ISO}" \
    "${ISO_DIR}"

###############################################################################
# Done
###############################################################################

echo
echo "========================================="
echo "VisualOS build completed successfully."
echo "ISO image:"
echo "  ${OUTPUT_ISO}"
echo "========================================="