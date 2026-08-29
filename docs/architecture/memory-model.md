# Memory Model

## Purpose

Describes VisualOS's physical/virtual memory design at the end of
Milestone 3 (PMM, paging, VMM, heap, page faults).

---

## Bootstrap Order

```
GRUB (Multiboot2)                                boot.asm
  ├─ saves multiboot_info_ptr (EBX)              → multiboot_info_ptr
  └─ loads kernel at _kernel_start (1 MiB)       → linker.ld

kernel_main()
  1. PMM     pmm_initialize_from_multiboot(mbp)   frame bitmap over usable RAM
  2. Paging  paging_initialize()                  identity-map usable RAM + 1 MiB
             paging_enable()                      CR3 := PD, CR0.PG := 1
  3. VMM     vmm_map_anon_region(0x80000000, 1M)  1 MiB of frames → heap window
  4. Heap    heap_initialize(pages, 1M)           first-fit free-list allocator
  5. sti     → interrupts live; boot verifies heap + timer
```

---

## Physical Memory Manager (PMM)

- **Source**: `kernel/memory/pmm.{h,c}`
- Consumes the Multiboot2 memory map: walks the type-6 tags in
  `multiboot_info_ptr` and records available regions (up to 32).
- Maintains a 4 KiB-frame bitmap covering usable RAM
  (~32438 frames on the default QEMU 128 MiB guest).
- Reserves: the low 1 MiB, the kernel image (`_kernel_start`..`_kernel_end`),
  and the Multiboot info structures.
- Allocation scans from `pmm_next_search`, cycling the bitmap within a
  window bounded by the high-water mark `pmm_search_end` (the highest
  frame index ever freed), so memory below that watermark is reused.
- Public API: `pmm_initialize_from_multiboot`, `pmm_alloc_frame`,
  `pmm_free_frame`, `pmm_free_frames`, `pmm_usable_frames`.

---

## Paging

- **Source**: `kernel/memory/paging.{h,c}`
- Two-level x86 paging: one page directory (PD) + page tables (PT),
  4 KiB pages, ~1024 entries each.
- `paging_initialize` identity-maps every recorded PMM region plus the
  low 1 MiB (page tables allocated via PMM).
- `paging_enable` loads the PD into CR3 and sets CR0.PG (plus WP).
- Mapping helpers: `paging_map_page`, `paging_unmap_page`,
  `paging_translate`; page tables are granted RW + present, pages are
  given RW + user-mapped as requested.

---

## Virtual Memory Manager (VMM)

- **Source**: `kernel/memory/vmm.{h,c}`
- Region-level API over the paging layer:
  - `vmm_map_region(addr, pages, flags)` — map `addr` to frames
  - `vmm_map_anon_region(addr, bytes, flags)` — allocate frames from PMM
  - `vmm_unmap_region(addr, bytes)` — unmap and free frames
  - `vmm_get_mapping(addr, &phys)` — query an existing mapping
- Anonymous maps roll back every page/frame on allocation failure.
- The kernel heap currently occupies `0x80000000` (1 MiB anon map).

---

## Kernel Heap

- **Source**: `kernel/memory/heap.{h,c}`
- Bump region initialized over a VMM-anonymous map.
- First-fit free-list; `kmalloc` splits a large block when it can fit a
  header + aligned payload + another block; `kfree` merges adjacent
  free neighbors (rebuild walk) and can return a whole region to the
  backing VMM map.
- Blocks carry a magic tag (`0x48454150`) and overflow guards; alignment
  is 8 bytes.

---

## Page Fault Handling

- **Source**: `kernel/memory/page_fault.{h,c}`
- Vector 14 routes to `page_fault_handle` in `kernel/arch/x86/isr.c`.
- `page_fault_handle` decodes CR2 and the error word
  (present / write / user / instruction-fetch), prints a diagnostic to
  serial + VGA, then escalates to `panic` (noreturn).
- Event emission is deferred to Milestone 6 (bridge integration).

---

## Current Memory Layout

| Region                     | Purpose                          |
|----------------------------|----------------------------------|
| 0x00000000 – 0x000FFFFF    | Low 1 MiB (reserved, identity)   |
| 0x00100000 – `_kernel_end` | Kernel image (reserved, identity)|
| `_kernel_end` – RAM top    | Usable frames (identity-mapped)  |
| 0x80000000 (1 MiB)         | Kernel heap (VMM anonymous map)  |