# Kernel backend: MMU, DMA, interrupts, retirement and presentation

Target: Poulsbo / SGX535 rev121. Distinguish public Linux numerical facts from the engineering policy proposed here. This chapter adds a host-executable MMU codec using exclusively pinned Linux v5.10 definitions. It performs no device access.

## 1. Own the PCI function once

The [upstream gma500 driver](https://github.com/torvalds/linux/tree/v5.10/drivers/gpu/drm/gma500) holds the PCI device, maps the display and SGX windows and manages its lifecycle. Its `psb_driver_load` maps the SGX window using the platform-specific offset. It is not a complete Mesa 3D renderer or a stable native command UAPI.

The independent backend should extend the existing driver ownership rather than create another competing PCI owner. DRM file-scoped handles must resolve to referenced GEM objects; userspace addresses and numerical handle values do not authorize device access. No process should program unchecked MMIO directly.

## 2. Page table layout: verified software arithmetic

Pinned primary source: [psb_drv.h, Linux v5.10](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_drv.h) (Git blob `9569263413164f861724bc378eb6b728a294baec`) and [mmu.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/mmu.c) (Git blob `505044c9a6732483411d4d03a8afe9fab7cb7db4`).

The header specifies `PSB_PTE_SHIFT = 12`, `PSB_PDE_SHIFT = 22` and `PSB_PDE_MASK = 0x003fffff`. The two index helper functions in mmu.c select the directory by shift 22 and the table entry by shift 12 masked with 0x3ff. On the 4 KiB x86 page configuration, this yields:

~~~text
GPU address 31          22 21          12 11           0
            +-------------+-------------+--------------+
            |directory idx| page-table  | byte offset  |
            +-------------+-------------+--------------+
                 10 bits       10 bits       12 bits
~~~

A directory index changes every 4 MiB; within that span there are 1024 4 KiB pages. Example: synthetic GPU address `0x01234567` means directory 4, table 0x234, byte offset 0x567. This is the public software decomposition, not proof of the reachable device address space. For a span ending at 4 GiB, exclusive-end calculations must use 64-bit arithmetic.

The source's `psb_mmu_mask_pte` combines a PFN shifted by the CPU PAGE_SHIFT and a flag mask. For the 4 KiB page configuration the public low flags are:

| Field | Numeric bit | Source name |
|---|---:|---|
| Valid | 0 | PSB_PTE_VALID |
| Write only | 1 | PSB_PTE_WO |
| Read only | 2 | PSB_PTE_RO |
| Cached | 3 | PSB_PTE_CACHED |

For this **host codec** the address is an already supplied page-aligned 32-bit page address, not a pointer or authenticated DMA address. It rejects high addresses, undocumented bits 11:4, missing valid, and simultaneous read-only/write-only as ambiguous. This is a conservative subset, not a statement of what undocumented hardware bits do. It preserves unknown status by refusal and never marks an allocation as coherent from the cached flag alone.

Use a true DMA mapping and platform-dependent memory visibility in the kernel. CPU virtual address, CPU physical address, bus address, GPU VA and display GTT address are separate types; never substitute one for another because they happen to be equal in a test machine.

## 3. DMA, SGX page tables and display GTT

The public [gtt.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/gtt.c) (Git blob `9278bcfad1bf4423cc44de353e60d0c7981256a1`) defines procedures for inserting and removing GTT mappings and pins. In contrast, mmu.c manages SGX side page tables. They are related but must be tracked independently. A scanout mapping is not permission for unrestricted shader DMA.

~~~mermaid
flowchart TD
 H["DRM file + handle"] --> O["Referenced GEM object"]
 O --> P["Pin backing and obtain DMA mapping"]
 P --> M["SGX MMU GPU-VA mapping"]
 P --> G["Display GTT mapping, when required"]
 M --> V["Cache + translation visibility"]
 V --> S["Qualified submission"]
 S --> R["Matched hardware retirement"]
 R --> F["Visibility and dma-buf / consumer fence"]
 F --> G
 R --> L["Release only after last consumer"]
~~~

Required ownership flow (design policy):

1. Resolve and reference all BOs under the authenticated client and reservation model.
2. Validate all access roles and extents, including read-only command/program windows and writable targets.
3. Pin pages and establish valid DMA mappings according to the Linux DMA API.
4. Build the GPU VA mappings; finish required translation and cache visibility before exposing the command.
5. Acquire completion and reservation objects before work is issued.
6. Retain all mappings and contents until the real engine no longer accesses them.

The Linux source uses CPU cache flushes and ordering in its MMU handling. Its `psb_mmu_flush_pd_locked` and `psb_mmu_flush` establish historical software behavior, not a universal sequence that can be issued concurrently with another owner. Do not copy a CPU-side flag into a new UAPI and claim it guarantees coherence.

For kernel-level integration consult [Linux DMA API](https://www.kernel.org/doc/html/v5.10/core-api/dma-api.html), [DRM memory management](https://www.kernel.org/doc/html/v5.10/gpu/drm-mm.html), [dma-buf sharing](https://www.kernel.org/doc/html/v5.10/driver-api/dma-buf.html) and selected [Vitrail kernel review fragments](https://github.com/reMESA-devgroup/vitrail/tree/vitrail-ng/vitrail-krn/review).

## 4. IRQ handling is not a completion receipt

The public [psb_irq.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_irq.c) (Git blob `361e3a0c5ab6b56b5405566d39fcefa338b3c8f0`) separates display events from the SGX interrupt path and reads the SGX event status banks. Its BIF-fault reporting includes requester classes such as TA, VDM, 2D, ISP, PBE, and USSE/PDS.

The public [event decoder](https://github.com/reMESA-devgroup/vitrail/tree/vitrail-ng/vitrail-3D/beta-core/regs) is a pure arithmetic decoder. The original IRQ handler has acknowledgements and reads with hardware effects. The new lab does not call them. A raw event bit (including pixel-end or TA-finished) cannot identify an individual operation, assure output correctness or prove cache visibility.

~~~mermaid
stateDiagram-v2
 [*] --> NotIssued
 NotIssued --> InFlight: accepted and issued
 NotIssued --> Rejected: validation failure
 InFlight --> Retired: matched authenticated receipt
 InFlight --> Quarantined: fault / timeout / unknown issue
 Retired --> Published: visibility established
 Published --> Released: last consumer retirement
 Quarantined --> Released: separately proven quiescence
~~~

Kernel design: use per-client job identities with a generation, keep stage-specific evidence separate, acknowledge only owned interrupts according to the device contract, signal success only on authenticated completion, and record the first observed fault. A stale IRQ or a different stage's event must never retire the current job. After a fault, retain resources until qualified recovery establishes absence of device access. An IRQ event alone is insufficient; no raw status-to-success shortcut.

## 5. Presentation

After a valid render receipt, establish correct memory visibility to the consumer, preserve the image layout (format, pitch, offset, modifier), and transfer an owned reference and synchronization primitive. DRI3 import, Present scheduling and scanout are separate milestones from SGX store completion. Native Wayland import likewise needs complete image and synchronization contracts; do not assume Xwayland or CPU copying proves that path.

For a proof of presentation record both the native job outcome and consumer-visible frame identity, compare the image with a separately computed expected result, and preserve that revision's source/build identity. A screenshot without an authenticated GPU path cannot prove physical acceleration; a GPU readback without a consumer cannot prove a visible frame.

## 6. Run the public host field lab

From the public repository root:

~~~sh
sh vitrail_ddk/tools/native-field-lab.sh
~~~

The lab compiles original checked page-address/PTE arithmetic, links the published launch-register helpers, and exercises SGX event decoding and the project resource lifecycle. The expected success line explicitly says **host only; no GPU**. Negative cases verify unchanged output on refusal, overflow, ambiguous flags, and retirement/publication ordering. All physical baselines and capability constraints remain unchanged.

See [native encoder roadmap](native-encoders.md), [implementation lab](implementation-lab.md), [resource flows](flows-memory.md), [presentation flows](flows-presentation.md) and [testing](testing.md).
