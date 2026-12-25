# Resources, caches and synchronization

## Mapping and lifetime are orthogonal

A buffer can be fully allocated yet not mapped into a GPU address space. A mapping can remain valid yet contain stale contents. A valid and visible resource can still be in flight and unsafe to recycle. Model these as distinct state variables rather than a single boolean such as `ready`. When a client writes a buffer, advance the content generation as appropriate and maintain the synchronization contract with previous readers. When it closes a handle, release the client's reference but preserve mappings retained by pending device work.

An MMU validator must range-check the effective address and every byte through the access footprint, not merely the first page. The public Linux software splits a 32-bit address by directory/table/offset (10/10/12 bits); a request crossing 0x003fffff to 0x00400000 spans two directory indices. The host field lab exercises these exact boundaries. It does not authenticate actual physical backing or prove that cache maintenance completed. See the [memory layout](memory-formats.md) and [kernel execution chapter](kernel-execution.md) for the numerical and synchronization breakdown.

[Source reference](https://docs.kernel.org/gpu/drm-mm.html) · [Implementation and evidence](uapi.md) · [Interactive hardware atlas](assets/hardware/index.html)

These entries describe operation-level contracts. The API and general architecture are documented separately from the bounded Vitrail implementation and actual SGX535 evidence. Hardware register/command bits are included only when already independently established; a software state name is not itself a hardware register.

## Buffer-object allocation and ownership
**Operation ID:** `bo` · **Units:** DRM → MMU

Track per-file GEM handle, backing, size and generation; explicit read/write roles; kernel separately validates ownership and extents.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** Typed resource contracts and physical fixtures.

**Failure modes and oracle:** EACCES, ENOMEM, stale handle. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glBufferData`, `glBufferSubData`, `glGetBufferPointerv`, `glGetBufferSubData`, `glMapBuffer`, `glUnmapBuffer`. See [complete API index](api-reference.md).

## GPU MMU and address translation
**Operation ID:** `mmu` · **Units:** MMU → DRM → DMA

Map pinned pages into admitted GPU address ranges; distinguish GPU VA, CPU virtual address, PFN and object offset. Retain until safe retirement.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** Bounded MMU contracts; full hardware register fields partial.

**Failure modes and oracle:** Fault, address overflow, invalid relocation. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## CPU map and vmap lifetime
**Operation ID:** `mapping` · **Units:** MMU → DRM → CACHE

Track active borrower and cached idle view separately from backing. R140 drops only confirmed idle CPU view while preserving BO and lease.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** R140 physical exact reuse regression.

**Failure modes and oracle:** EACCES, use after unmap, incoherent alias. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Pitch, tiling and format layout
**Operation ID:** `layout` · **Units:** MMU → TEX → PBE → 2D

Validate format block size, row stride, extent, alignment and tiling descriptor; data layout is distinct from modifier encoding.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** Bounded linear/twiddled routes; full format grammar gaps.

**Failure modes and oracle:** Rows shifted, swizzled pixels, out-of-range reads. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Address relocation & role validation
**Operation ID:** `relocation` · **Units:** MMU → DRM → VDM

Resolve object ID + bounded offsets after ownership/pin checks; avoid hard-coded physical addresses. Separate command image from relocation manifest.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** Typed envelope tested.

**Failure modes and oracle:** Wrong address units, overflow, cross-client access. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Coherency and cache transitions
**Operation ID:** `cache` · **Units:** CACHE → MMU → DMA

Synchronize CPU/engine access at defined ownership transitions; cache flush must correspond to exact producer/consumer semantics. Do not invent cache register sequences.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** Host/software contract; full physical coherency pending.

**Failure modes and oracle:** Stale pixel, torn transfer, alias races. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## DMA and asynchronous access
**Operation ID:** `dma` · **Units:** DMA → MMU → FENCE

Validate direction, bytes, alignment, bounded destination, pinned mapping, descriptor lifetime. On uncertain completion retain reachable memory.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** Bounded paths; MSVDX LLDMA gap.

**Failure modes and oracle:** Overrun, timeout, MMU fault, late DMA. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## DMA-BUF import/export
**Operation ID:** `import` · **Units:** DRM → MMU → FENCE → DISPLAY

Validate imported dimensions, pitch, format/modifier, handle ownership, producer fence and consumer release. Exported FD is not proof of consumption.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** R143 DRI3 pixmap export physical.

**Failure modes and oracle:** BadPixmap, wrong format, stale FD/fence. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Texture, BO and DPM pressure
**Operation ID:** `pressure` · **Units:** MMU → DPM → DRM

Track resident live vs idle objects, evict only safe inactive resources, reject when budget exhausted. Preserve content and bounded memory on 1 GB systems.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** R138 host/QEMU path; physical pressure qualification incomplete.

**Failure modes and oracle:** ENOMEM, duplicated allocation, stalls. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Fence, completion and retirement
**Operation ID:** `sync` · **Units:** FENCE → DRM → DMA

Tie fence to exact owner/generation/job; submitted/retired/visible are separate. Publish only qualified completion; retain uncertain work.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** Scoped native receipts, R140/R143.

**Failure modes and oracle:** Stale fence, premature free, false retirement. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Multi-client and context isolation
**Operation ID:** `concurrency` · **Units:** DRM → MMU → FENCE

Explicit file/context ownership, resource lifetime and serialization; independent contexts must not access each other's BOs or release active work.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** Guarded; full multi-client matrix pending.

**Failure modes and oracle:** EBUSY, EACCES, cross-client stale handle. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Batching, latency and backpressure
**Operation ID:** `scheduler` · **Units:** DRM → DPM → FENCE

Group only compatible ordered draws, measure latency and memory, cap in-flight work and respect flush/present deadlines. Burst controller is experimental.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** Historical two-draw physical; Burst host/QEMU only.

**Failure modes and oracle:** Reordering, long latency, pressure, premature fence. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Failure containment and reset
**Operation ID:** `recovery` · **Units:** DRM → MMU → FENCE

Distinguish rejected-before-issue from issued-unknown; quarantine potentially accessible BOs, halt new jobs, recover only via qualified sequence.

**Implementation anchor:** Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.

**Evidence / limits:** Guarded; broad reset/recovery physical pending.

**Failure modes and oracle:** Uncertain work, EOWNERDEAD, ETIMEDOUT, global hang. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.
