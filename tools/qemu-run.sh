#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
#
# VisualOS - qemu-run.sh
#
# Purpose:
#   Launches the built kernel image in QEMU with correct flags.
#
# Responsibility:
#   Redirect the serial port to stdout, disable auto-reboot on
#   triple-fault, and boot the VisualOS ISO.
#
# Milestone:
#   M1 - Core Kernel Foundations
#
# Dependencies:
#   - tools/build.sh
#   - qemu-system-i386

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

ISO="${ROOT_DIR}/build/VisualOS.iso"

if [[ ! -f "${ISO}" ]]; then
    echo "Error: ${ISO} not found. Run ./tools/build.sh first." >&2
    exit 1
fi

if ! command -v qemu-system-i386 >/dev/null 2>&1; then
    echo "Error: qemu-system-i386 not found." >&2
    exit 1
fi

qemu-system-i386 \
    -cdrom "${ISO}" \
    -serial stdio \
    -no-reboot \
    -display cocoa,zoom-to-fit=on \
    -full-screen
