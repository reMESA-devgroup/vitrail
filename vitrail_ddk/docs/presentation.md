# 2D, framebuffer and presentation

Rendering into a BO, handing a DMA-BUF to a consumer and presenting a visible window are separate milestones. The working default WebGL path uses physical SGX shader execution and Xorg/DRI3 evidence. Publication requires a correlated resource, native receipt and correct consumer pixels, not just successful export.

## R132/R133 GPU scissor

```mermaid
sequenceDiagram
 participant Original as Original COLOR BO
 participant Copy as Native 2D engine
 participant Scratch as Private COLOR BO
 participant SGX as SGX 3D
 Original->>Copy: Full-frame pre-copy
 Copy->>Scratch: Retired initial destination
 SGX->>Scratch: Native draw, original viewport
 Scratch->>Copy: After physical draw retirement
 Copy->>Original: Resolve only clipped rect
 Note over Original: Pixels outside rect stay unchanged
```

R131 viewport reparameterization failed the physical exterior-pixel oracle. R132 replaces it with private scratch BGRA and two native 2D copies. Pre-copy preserves destination values for blending. The original shader and viewport remain unchanged, and only the half-open scissor rectangle is copied back. Original/scratch BOs must be disjoint with checked epochs and retirement, and uncertain execution must retain references. Scope is the experimentally gated private persistent BGRA depthless untextured F32 route, no feedback/queries or shared/mapped target; unsupported states refuse. The two GPU copies are **not zero-copy**.

R132 empty scissor exposed a frontend issue: the calloc-zero Mesa state cache suppressed the first legal empty setter. R133 updates st_atom_scissor.c to publish canonical empty state and records acceptance in Vitrail; empty draws produce no native scene or copy. R133 verified variable-W geometry, wide and partial rectangles, 1px, zero/external rect and gate-off.

## Other display paths

- R118b proves private→shared BGRA copy, R119 partial copy, R120/R123 depth/stencil packed mask paths. Each has specific dimensions, typing and lifetime checks.
- R114 real visible local page; R127 default WebGL visible local output (496 pixels).
- R127 exports glBlitFramebufferANGLE separately in GLES2 lookup/dispatch. The private extension path remains gate-off by default. Export alone did not fix WebKit's preserved framebuffer crash.
- R128 optional consumer patch for WebKitGTK 2.54.3 loader is tested in an isolated fixture; complete browser rebuild and physical validation are outstanding.
- WhatsApp/Discord public windows have real scene receipts but neither is qualified usable. Diagnose network/application initialization separately from the compositor. Do not capture or export private sessions.

Xorg-wide 2D acceleration, accelerated native Wayland, KMS/flip/scanout and overlay retirement are separate validations. XWayland does not prove native Wayland. No general direct scanout guarantee.

Main source: vitrail_screen.c, vitrail_twod.c, vitrail_present.c, vitrail_dri.c, vitrail_x11_loader.c, vitrail_drm_display.c, and matched 2D UAPI/handler. Use the matching source and physical evidence to trace the exact revision.

R138 revalidated the default WebGL path on real hardware. The later WhatsApp trial encountered EACCES at a repeated typed copy after a render target was sampled as a texture; a rejected copy must not be treated as a completed scene or resolved by bypassing ownership checks.

R140 resolved the isolated reuse case without bypassing the admission check: after the job retired, the kernel verified that the cached CPU vmap had no active owner or borrowed reference and released only that mapping. The physical test verified both render targets and the intervening sample, with zero mismatches and zero CPU copies. See [R140 implementation and fixture](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-krn/review/r140/README.md). This does not qualify every compositor state or a complete browser UI.

## From rendered image to an interactive Xorg window

Rendering and scanout do not have to be the same allocation. A private render target can be shared directly only when the consumer accepts the format, modifier, pitch, offset and synchronization contract. If it cannot, a native 2D copy to a compatible shared image may be a legitimate alternative. That route is hardware-assisted but not zero-copy. CPU staging, native 2D staging, direct DMA-BUF sharing and direct display-plane scanout must be measured separately.

The native 2D engine has source and destination bounds and overlap traversal constraints. An in-place copy from x=0…63 to x=16…79 would overwrite source pixels needed by later elements if processed left-to-right. A right-to-left traversal preserves the unread source in this illustrative horizontal case; row-direction matters for vertical overlap as well. The public 2D copy codec demonstrates a bounded numerical grammar using Linux gma500 definitions; see the [public 2D source guide](https://github.com/reMESA-devgroup/vitrail/tree/vitrail-ng/vitrail-2d/beta-core). Its host tests do not establish a live DRI3 data path.

An Xorg DRI3 Pixmap needs an actual shared buffer import/export, matching geometry and a lifetime associated with X resources. Present has separate scheduling and completion/idle semantics: presentation completion is not necessarily permission to reuse storage if another consumer still retains it. A visual test should pair a unique frame pattern with every submitted buffer and track identity, submission retirement, consumer import and actual displayed result. A window that never updates is still a failure even if the rendering queue reports successful operations.

The historical private DDX R143 made controlled 24-bit and 32-bit pixmap export and an EGL pbuffer readback pass on the Mini. That qualification was for selected buffer-sharing paths, not arbitrary desktop acceleration on VAIO P or Wayland. Native Wayland requires its own buffer importer and render/display synchronization; using Xwayland underneath does not qualify native Wayland presentation.

## Timing and bandwidth interpretation

At 60 Hz a display interval is approximately 16.67 ms. A 1280 × 800 32-bpp image contains 4,096,000 raw bytes. One full-surface copy moves at least that much source data and that much destination data, roughly 8.192 MB before metadata, cache or additional reads. At 60 such copies/s this would mean 491.52 MB/s of traffic for that operation alone. Actual DRAM traffic is implementation- and cache-dependent; these simple byte-count calculations are not benchmarks. Avoid full-frame copies for small damaged rectangles when the validated format, clipping and synchronization permit a smaller update.

A high FPS number without latency, correct pixels and no frame losses does not establish a daily-use desktop. Measure first content response and total presentation latency, count fully retired GPU scenes separately from displayed frames, and include memory pressure and multiple-client workloads. See [kernel execution and presentation](kernel-execution.md) for the resource-release boundary and [errors](errors.md) for diagnosis.
