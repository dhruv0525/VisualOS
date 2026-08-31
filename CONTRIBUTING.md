# Contributing to VisualOS

Thank you for your interest in contributing to VisualOS! This guide
explains how to build, test, and submit changes for both the kernel and
the host-side Bridge tooling.

Please also read:

- [Code of Conduct](CODE_OF_CONDUCT.md) — expected behavior for everyone
- [Security Policy](SECURITY.md) — how to report vulnerabilities
- [ARCHITECTURE.md](ARCHITECTURE.md) — the full component layout
- [ROADMAP.md](ROADMAP.md) — the milestone plan

---

## Prerequisites / Toolchain

VisualOS is currently developed on **macOS (Apple silicon)** and targets
an i686 (32-bit x86) freestanding kernel. To build you need:

| Tool          | Purpose                                          | Notes                              |
|---------------|--------------------------------------------------|------------------------------------|
| `i686-elf-gcc`| Cross-compiling the freestanding kernel          | Must target `i686-elf`             |
| `i686-elf-grub-file` / `grub-mkrescue` | Multiboot2 check & ISO build | Ships with `i686-elf-grub`         |
| `make`        | Building the kernel and host tests               |                                    |
| `qemu-system-i386` | Running the kernel in an emulator           |                                    |
| `node` >= 22 + `npm` | Building and testing the Bridge            |                                  |
| `typescript` + `@types/node` | Compiling the Bridge (pinned, installed via `npm`) |                         |

> The kernel must be cross-compiled with `i686-elf-gcc`; do not use the
> host `gcc`/`clang` for kernel sources. Sources under `kernel/tests/`
> are compiled against the **host** C compiler for unit testing.

---

## Building & Running

### Kernel + ISO

```bash
./tools/build.sh          # builds the kernel + packages a bootable ISO
./tools/qemu-run.sh       # boots the ISO in QEMU with serial on stdout
```

For a clean kernel rebuild:

```bash
make -C kernel clean && make -C kernel
```

Verify the image:

```bash
i686-elf-grub-file --is-x86-multiboot2 kernel/build/kernel.elf
i686-elf-readelf -h kernel/build/kernel.elf   # expect ELF32 / Intel 80386
```

### Kernel unit tests (host-compiled)

```bash
make -C kernel/tests
./kernel/tests/build/test_pmm test
./kernel/tests/build/test_heap test
```

### Bridge (build + test)

```bash
npm ci                   # install pinned dev dependencies in bridge/
npm run test             # compiles TS and runs the node:test suite
npm run build            # tsc compile only
```

The Bridge test suite lives in `bridge/tests/` and currently uses Node's
built-in `node:test` runner (no extra test framework dependency).

---

## Project Layout

```
kernel/        Freestanding i686 kernel (boot, drivers, memory, scheduler,
               syscalls, events, diagnostics)
bridge/        Host-side TS: protocol schema, decoder, encoder, transport,
               session recording, tests
visualizer/    (future) React + TypeScript visualizer
docs/          Architecture, development, milestones, tutorials, ADRs
tools/         build.sh, qemu-run.sh, debug-gdb.sh (GDB attach)
examples/      Sample runtime visualizations and fixtures
tests/         Integration/test fixtures
```

---

## Branching & Workflow

- The default development branch is **`develop`**. `main` tracks released
  states.
- Create a feature branch off `develop` for your work:
  `git checkout -b feat/my-change develop`
- Do not commit directly to `main` unless you are a maintainer doing a
  release.
- Do **not** force-push, rewrite shared history, or create tags without a
  maintainer's direction.

### Commit message convention

Please use [Conventional Commits](https://www.conventionalcommits.org/):

```
<type>(<scope>): <subject>
```

- Types: `feat`, `fix`, `docs`, `refactor`, `test`, `chore`, `style`,
  `perf`, `build`, `ci`, `revert`.
- Scope examples: the milestone or subsystem (`m6`, `bridge`, `kernel`,
  `scheduler`, `memory`, `events`, `docs`).
- Uni-typed prefix (e.g. `feat(m6): implement ...`), imperative mood,
  concise subject line.

Example:

```
feat(m6): implement kernel event pipeline and bridge
```

---

## Pull Request Flow

1. Fork the repository and create your branch off `develop`.
2. Make focused, well-scoped changes. Keep unrelated refactors separate.
3. Run the relevant checks:
   - `./tools/build.sh` (kernel compiles clean)
   - the kernel host tests (`make -C kernel/tests && ...`)
   - `npm run test` (Bridge suite) for any Bridge changes
4. Update documentation if the change affects user-facing behavior,
   architecture, or the public API (see `docs/architecture/`).
5. Open a Pull Request against `develop`.
6. Reviewers will check that the PR:
   - Builds cleanly and passes the tests above
   - Introduces no accidental regressions to earlier milestones
   - Follows the coding standards (below)
   - Contains a clear commit history
   - Includes no secrets, generated artifacts, or unrelated changes

---

## Coding Standards

Please follow the project's coding standards and engineering guidance:

- `docs/development/coding-standards.md`
- `docs/development/engineering-standards.md`
- `docs/development/development-guide.md`

Highlights:

- Keep the kernel freestanding: no host libc in `kernel/` sources.
- No blocking, dynamic allocation, or recursion in interrupt context.
- Match the existing code style (brace style, naming, file header
  `SPDX-License-Identifier: MIT` blocks) of the file you are editing.
- Do not add debug `printf`/`kprintf` noise or temporary files to a PR.

---

## Documentation

- Architecture: `ARCHITECTURE.md`
- Roadmap: `ROADMAP.md`
- Changelog: `CHANGELOG.md` (update under `[Unreleased]` for user-visible changes)
- Protocol details: `docs/architecture/event-protocol.md` (keep in sync
  with `kernel/events/event_types.h`)

## Questions

Open a GitHub issue on the project
([`dhruv0525/VisualOS`](https://github.com/dhruv0525/VisualOS)) or reach
out to the maintainer. Thank you for contributing!
