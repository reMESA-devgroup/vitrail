# Resources, caches and synchronization

## Mapping and lifetime are orthogonal

A buffer can be fully allocated yet not mapped into a GPU address space. A mapping can remain valid yet contain stale contents. A valid and visible resource can still be in flight and unsafe to recycle. Model these as distinct state variables rather than a single boolean such as `ready`. When a client writes a buffer, advance the content generation as appropriate and maintain the synchronization contract with previous readers. When it closes a handle, release the client's reference but preserve mappings retained by pending device work.

An MMU validator must range-check the effective address and every byte through the access footprint, not merely the first page. The public Linux software splits a 32-bit address by directory/table/offset (10/10/12 bits); a request crossing 0x003fffff to 0x00400000 spans two directory indices. The host field lab exercises these exact boundaries. It does not authenticate actual physical backing or prove that cache maintenance completed. See the [memory layout](memory-formats.md) and [kernel execution chapter](kernel-execution.md) for the numerical and synchronization breakdown.

[Primary domain reference](https://docs.kernel.org/gpu/drm-mm.html) · [Domain implementation background](uapi.md) · [Evidence and source methodology](operation-methodology.md) · [Interactive hardware atlas](assets/hardware/index.html)

<a id="op-bo"></a>
## Buffer-object allocation and ownership
**Operation ID:** `bo` · **Units:** DRM → MMU

The original host ownership model begins from a nonzero identity and byte length, maps it with alignment, and keeps its operation state separate from readable publication. A real kernel resolves file-owned GEM handles and backing independently.

**Published source:** [vitrail-3D/beta-core/include/remesa/resource.h · remesa_resource_init](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/include/remesa/resource.h).

**Worked example:** A 4,096-byte BO at GPU VA 0x10000 can cover [0x10000,0x11000); access starting at offset 4092 with size 8 crosses the end.

**Verification strategy:** Run driver-lab.sh with invalid ranges and busy unmap; test kernel handle ownership using distinct clients before claiming physical isolation.

**Evidence scope:** Typed resource contracts and physical fixtures.

**Related API entries:** `glBufferData`, `glBufferSubData`, `glGetBufferPointerv`, `glGetBufferSubData`, `glMapBuffer`, `glUnmapBuffer`. See the [core API index](api-reference.md).

<a id="op-mmu"></a>
## GPU MMU and address translation
**Operation ID:** `mmu` · **Units:** MMU → DRM → DMA

Public Linux v5.10 SGX-side software decomposes 32-bit byte addresses as directory/table/offset 10/10/12 bits for 4 KiB pages. The checked PTE codec covers valid/RO/WO/cached numerical flags; actual DMA page ownership is separate.

**Published source:** [vitrail_ddk/tools/native-fields.h · vd_va_split](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_ddk/tools/native-fields.h).

**Worked example:** VA 0x01234567 gives directory 4, table 0x234, offset 0x567. A span of two bytes at 0x003FFFFF crosses a directory boundary.

**Verification strategy:** Run native-field-lab.sh: 1,048,576 VA and 6,291,456 PTE round trips and 4,090 refusals. These establish field arithmetic, not live translation/cache behavior.

**Evidence scope:** Bounded MMU contracts; full hardware register fields partial.

<a id="op-mapping"></a>
## CPU map and vmap lifetime
**Operation ID:** `mapping` · **Units:** MMU → DRM → CACHE

CPU mapping lifetime, GPU mappings and backing references need independent ownership. Retaining a cached vmap can reduce redundant work but must never keep or return a pointer after backing changes or retire is ambiguous.

**Published source:** [vitrail-krn/review/r140/test-policy.c](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-krn/review/r140/test-policy.c).

**Worked example:** Two maps of the same still-owned cached BO may reuse a mapping; if backing generation changes from 9 to 10, the old cached mapping must not be returned as current.

**Verification strategy:** Reproduce R140 host policy tests and scoped physical retained-mapping regression; exercise concurrent map/unmap and terminal error teardown separately.

**Evidence scope:** R140 physical exact reuse regression.

<a id="op-layout"></a>
## Pitch, tiling and format layout
**Operation ID:** `layout` · **Units:** MMU → TEX → PBE → 2D

Linear images describe pitch, plane offset, format and actual backing span. Tiled/compressed/multiplane format calculation is a different contract; a linear offset formula does not describe twiddled SGX tiles.

**Published source:** [vitrail-3D/vitrail_dmabuf_snapshot.h · remesa_dmabuf_layout](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_dmabuf_snapshot.h).

**Worked example:** 1280×800 BGRA at tight pitch 5120 occupies 4,096,000 bytes; pitch 5184 reaches 4,147,136 exclusive for visible rows.

**Verification strategy:** Use padded pitch and nonzero offsets, verify last row and reject overflow. Compare exact layout/control path for each actual target format.

**Evidence scope:** Bounded linear/twiddled routes; full format grammar gaps.

<a id="op-relocation"></a>
## Address relocation & role validation
**Operation ID:** `relocation` · **Units:** MMU → DRM → VDM

A relocation joins an already retained allocation with a checked entry offset/length and hardware data role. Published helper models a historical software entry window, not execution authentication. Unknown control bits remain absent.

**Published source:** [vitrail_ddk/reference/helpers/vitrail_program_registers.h · remesa_use_entry_prepare](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_ddk/reference/helpers/vitrail_program_registers.h).

**Worked example:** A 512 KiB window begins at base; entry offset 0x1000 and program size 0x100 fit its numerical span, while an interval crossing the admitted window must fail.

**Verification strategy:** Run launch helper bounds and pair tests, including unrepresentable offset or overlapping program ranges, then verify ownership separately before native use.

**Evidence scope:** Typed envelope tested.

<a id="op-cache"></a>
## Coherency and cache transitions
**Operation ID:** `cache` · **Units:** CACHE → MMU → DMA

A texture write becomes usable only after the exact writer retires and visibility is established. Software wait callbacks and native cache operations are separate; a cached CPU view may not contain the new GPU generation.

**Published source:** [vitrail-3D/beta-core/vitrail_texture.h · remesa_texture_wait](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_texture.h).

**Worked example:** If a texture contains generation 4 before a GPU write and generation 5 afterward, reading the old cached copy yields stale data even if both mappings are valid.

**Verification strategy:** Use distinct content epochs and readback/copy in alternating producer-consumer order; pending and terminal wait failures must not expose invalid content.

**Evidence scope:** Host/software contract; full physical coherency pending.

<a id="op-dma"></a>
## DMA and asynchronous access
**Operation ID:** `dma` · **Units:** DMA → MMU → FENCE

Pinning pages and obtaining DMA addresses precede safe device access. Retain all mappings and references until the device quiesces for the matching job; DMA direction and visibility contracts are distinct from CPU pointer values.

**Architecture reference:** [kernel-execution.md](kernel-execution.md).

**Worked example:** A 4,096-byte first page plus a second page are required for an access from offset 4092 of length 8, even if the first mapped page is valid.

**Verification strategy:** Test cross-page ranges, read/write access roles and retirement; no real DMA is established by the host PTE arithmetic or a CPU memcpy.

**Evidence scope:** Bounded paths; MSVDX LLDMA gap.

<a id="op-import"></a>
## DMA-BUF import/export
**Operation ID:** `import` · **Units:** DRM → MMU → FENCE → DISPLAY

Shared-image import requires a real referenced FD, layout and synchronization with producer. The published helper represents a bounded shared-image transfer contract; kernel import and Xorg consumer lifetime remain different.

**Published source:** [vitrail-3D/vitrail_dmabuf_shared.h · remesa_shared_open](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_dmabuf_shared.h).

**Worked example:** A 64×64 32-bpp producer with pitch 320 cannot be imported as pitch 256 merely because width and height match; rows would drift by 64 bytes.

**Verification strategy:** Import coordinate-coded pixels and compare exact layout plus fence ordering. Historical R143 physical DRI3 export does not qualify every format/modifier or consumer.

**Evidence scope:** R143 DRI3 pixmap export physical.

<a id="op-pressure"></a>
## Texture, BO and DPM pressure
**Operation ID:** `pressure` · **Units:** MMU → DPM → DRM

The public staging predicate restricts upload-only storage to selected resource bindings, formats and shapes. It is not permission to lower live render target capacity or lose existing texture contents under pressure.

**Published source:** [vitrail-3D/vitrail_texture_residency.h · remesa_texture_staging_eligible](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_texture_residency.h).

**Worked example:** A sampler-only 1024×1024 RGBA8 level consumes 4 MiB logical storage; four such levels total 16 MiB before mipmaps/padding. A shared or renderable image has additional obligations.

**Verification strategy:** Use multiple retained textures near the budget and partial updates; compare previously uploaded data and reject unsupported staging roles. R138 host/QEMU acceptance did not prove physical behavior.

**Evidence scope:** R138 host/QEMU path; physical pressure qualification incomplete.

<a id="op-sync"></a>
## Fence, completion and retirement
**Operation ID:** `sync` · **Units:** FENCE → DRM → DMA

Retirement and publication are separate state transitions. A retired producer can become readable only through the matching operation and a separately established visibility contract; a fence signal alone cannot authenticate every output.

**Published source:** [vitrail-3D/beta-core/include/remesa/resource.h · remesa_resource_publish](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/include/remesa/resource.h).

**Worked example:** Operation 7 retires; reading before publish remains UNPUBLISHED. Publishing with a matching ID makes the validated span readable, subject to actual consumer ownership.

**Verification strategy:** Run driver-lab.sh stale receipt and before/after publish tests, then test real fences and DRI3/Present identity, not only API return success.

**Evidence scope:** Scoped native receipts, R140/R143.

<a id="op-concurrency"></a>
## Multi-client and context isolation
**Operation ID:** `concurrency` · **Units:** DRM → MMU → FENCE

Reservation synchronization must prevent conflicting writers and maintain references when issuance is uncertain. Host resource handles are per-owner; numerical equality between handles is not shared authority.

**Published source:** [vitrail-krn/review/remesa_render_sync.inc](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-krn/review/remesa_render_sync.inc).

**Worked example:** Client A handle 5 and client B handle 5 may resolve to entirely different BOs; neither may use the other's read/write role without an authenticated sharing path.

**Verification strategy:** Exercise two independent clients with overlapping application names, concurrent readers and writers, busy acquisition and teardown while in flight. Full physical matrix remains pending.

**Evidence scope:** Guarded; full multi-client matrix pending.

<a id="op-scheduler"></a>
## Batching, latency and backpressure
**Operation ID:** `scheduler` · **Units:** DRM → DPM → FENCE

Burst is a host policy planner for draw batching, latency, pressure and observed retirement; its typed action choices can request waiting or backpressure rather than risking a forced flush. It does not perform hardware scheduling on its own.

**Published source:** [vitrail-3D/experimental/burst/vitrail_burst.h · vb_plan](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/experimental/burst/vitrail_burst.h).

**Worked example:** A planning example: two compatible scenes complete in 200 ms total; 100 ms/scene is amortized throughput, not frame latency. Resource and ordering dependencies can prohibit batching.

**Verification strategy:** Run test_vitrail_burst.c on histories and invalid appends; then use real compatible draw counts, exact pixel/receipt results and measured consumer presentation as independent physical criteria.

**Evidence scope:** Historical two-draw physical; Burst host/QEMU only.

<a id="op-recovery"></a>
## Failure containment and reset
**Operation ID:** `recovery` · **Units:** DRM → MMU → FENCE

A terminal uncertain writer quarantines contents. Teardown-only retirement can establish that a writer no longer accesses backing but cannot reclassify its failed pixels as valid. Distinguish preserved data references from successful output.

**Published source:** [vitrail-3D/beta-core/vitrail_texture.h · remesa_texture_retire_quarantine](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_texture.h).

**Worked example:** If writer serial 12 fails with an ambiguous error, serial 11 retirement is stale; even successful teardown for 12 cannot make the quarantined image readable again.

**Verification strategy:** Run terminal failure and wrong-retirement tests; physically test recovery only through qualified reset/drain and known-good after-state, never by shrinking safety timeouts.

**Evidence scope:** Guarded; broad reset/recovery physical pending.
