# Security Policy

## Non-Production Posture

VisualOS is an **educational operating system and visualization platform**.
It is built to make kernel internals observable and understandable, not to
provide production-grade security guarantees. It runs in an emulator
(QEMU) and is intended for learning and experimentation. **Do not rely on
VisualOS, in whole or in part, as a secure environment** for sensitive
data or production workloads.

This repository may contain intentionally simplified kernel code, an
early-stage memory manager, and an incomplete systems-call boundary. No
hardening claims are made, and there is no expectation of confidentiality
or integrity guarantees at this stage.

## Supported Versions

VisualOS is under active development and does not yet have a stable
release line. There are no officially "supported" security-fix versions.

| Version | Supported          |
|---------|--------------------|
| develop | ❌ (development, no guarantees) |
| main    | ❌ (development, no guarantees) |

Once VisualOS reaches a stable release, this section will be updated to
describe which release lines receive security fixes.

## Reporting a Vulnerability

Please report potential security issues privately rather than through
public issues, to give maintainers time to respond.

- **Primary contact:** The project maintainer — Dhruv Thakor
  (`dx.dt2425@gmail.com`)
- **Preferred method:** Open a GitHub issue **only** if it is not
  security-sensitive. For anything security-related, email the contact
  address above or reach the maintainer via the GitHub profile
  [`dhruv0525`](https://github.com/dhruv0525).

When reporting, please include:

- A description of the issue and its potential impact
- Steps to reproduce (including the QEMU/emulator configuration used)
- Any relevant logs or captured serial/event output
- Your suggested impact severity, if any

### What to expect

- A confirmation of receipt within a few business days.
- A status update once the issue has been assessed.
- Coordinate a public disclosure date (typically 90 days for confirmed
  issues) before it is made visible in a public issue or release note.

Thank you for helping keep VisualOS safe as it grows.
