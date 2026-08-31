# VisualOS Roadmap

## Completed

| Milestone | Status |
|-----------|--------|
| M0-A1 Toolchain Setup | ✅ |
| M0-A2 Boot Pipeline | ✅ |
| M0-A3 VGA Text Driver | ✅ |
| M1 Panic Subsystem | ✅ |
| M1 Runtime Library (string.h/string.c) | ✅ |
| M1 printf (kprintf) | ✅ |
| M1 Serial Driver | ✅ |
| M2 Interrupt Manager | ✅ |
| M2 GDT + IDT (x86) | ✅ |
| M2 PIC + ISR dispatch | ✅ |
| M2 PIT Timer | ✅ |
| M3 Physical Memory Manager | ✅ |
| M3 Paging | ✅ |
| M3 Virtual Memory Manager | ✅ |
| M3 Heap | ✅ |
| M4 Process Management | ✅ |
| M4 Context Switching | ✅ |
| M4 Scheduler | ✅ |
| M5 System Calls | ✅ |
| M5 ELF Loader (embedded user program) | ✅ |
| M6 Event Transport | ✅ |
| M6 Bridge Integration (protocol/decoder/encoder/transport/recorder) | ✅ |
| M6 Recording | ✅ |

---

## Upcoming

### M7

- Visualizer MVP
- Replay Engine
- Interactive Timeline

### M7-adjacent Bridge backlog (beyond M6 scope)

- Metrics engine (`bridge/metrics/` — metric_defs, aggregator, metrics_api)
- Session exporter / portable archives (`bridge/recorder/session_exporter.ts`)

---

Detailed milestone documentation will be maintained under:

```
docs/milestones/
```