# 2D engine and desktop composition

## 2D engine responsibilities and safe copy

A copy request describes source and destination surfaces, rectangles, layout and operation semantics. If the underlying allocation aliases, relative offsets and row pitches determine whether writing one destination pixel overwrites a source needed later. Choosing a traversal direction is necessary but may not suffice for arbitrary transformed or differently laid-out aliases; refuse cases outside the verified copy grammar. A clear or fill additionally needs an exact destination format and mask; using a raw full-word fill would be wrong for an operation that must preserve one packed aspect.

The published Linux-derived 2D helper validates a bounded copy/fill grammar on the host. Its numeric packet format is separate from 3D native scene command encoding and is not a raw userspace execution right. The kernel must resolve owned buffers independently, synchronize reads/writes and authenticate retirement. Actual presentation is another stage: exporting an FD is not the same as showing its contents. See [presentation](presentation.md), [kernel execution](kernel-execution.md) and the [2D source guide](https://github.com/reMESA-devgroup/vitrail/tree/vitrail-ng/vitrail-2d/beta-core).

[Source reference](https://docs.kernel.org/gpu/drm-kms.html) · [Implementation and evidence](presentation.md) · [Interactive hardware atlas](assets/hardware/index.html)

These entries describe operation-level contracts. The API and general architecture are documented separately from the bounded Vitrail implementation and actual SGX535 evidence. Hardware register/command bits are included only when already independently established; a software state name is not itself a hardware register.

## Solid fill
**Operation ID:** `fill` · **Units:** 2D → MMU → FENCE

Compute bounded destination rect, pitch and format; preserve masks and pixels outside rect. Small CPU fills can be a distinct desktop policy, not fake 3D fallback.

**Implementation anchor:** Gallium resource_copy_region, blit, flush_resource; vitrail_twod.c, vitrail_present.c, vitrail_dri.c, vitrail_drm_display.c and paired 2D UAPI. Xorg/Wayland consumers have separate ownership.

**Evidence / limits:** R143 physical BGRA fill, scoped.

**Failure modes and oracle:** Wrong alpha, pitch, out-of-bounds, small-op overhead. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Native rectangular copy
**Operation ID:** `copy` · **Units:** 2D → MMU → FENCE

Check source/destination extents, pitches, format compatibility, ownership and retirement. Copy is not zero-copy even without CPU.

**Implementation anchor:** Gallium resource_copy_region, blit, flush_resource; vitrail_twod.c, vitrail_present.c, vitrail_dri.c, vitrail_drm_display.c and paired 2D UAPI. Xorg/Wayland consumers have separate ownership.

**Evidence / limits:** R118b/R132/R133/R140 physical.

**Failure modes and oracle:** Wrong coordinates, EACCES, stale mapping, overlap. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Overlapping copy / directional blit
**Operation ID:** `overlap` · **Units:** 2D → MMU

Memmove-like semantics need traversal or scratch strategy; verify both directions and exterior. Do not assume arbitrary overlap allowed.

**Implementation anchor:** Gallium resource_copy_region, blit, flush_resource; vitrail_twod.c, vitrail_present.c, vitrail_dri.c, vitrail_drm_display.c and paired 2D UAPI. Xorg/Wayland consumers have separate ownership.

**Evidence / limits:** General contract; complete native coverage pending.

**Failure modes and oracle:** Self-overwrite, corrupted rectangle. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Scissor resolve
**Operation ID:** `clipped-resolve` · **Units:** 2D → PBE → FENCE

Preserve destination with pre-copy, draw in scratch, resolve just half-open clipped region after retirement.

**Implementation anchor:** Gallium resource_copy_region, blit, flush_resource; vitrail_twod.c, vitrail_present.c, vitrail_dri.c, vitrail_drm_display.c and paired 2D UAPI. Xorg/Wayland consumers have separate ownership.

**Evidence / limits:** R132/R133 physical, two GPU copies.

**Failure modes and oracle:** Outside pixels modified, wrong blend, premature read. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Scaled or filtered blit
**Operation ID:** `scaled-blit` · **Units:** 2D → TEX → USSE

Scaling requires source/destination mapping and filter semantics; same-size copy proof does not establish scaler.

**Implementation anchor:** Gallium resource_copy_region, blit, flush_resource; vitrail_twod.c, vitrail_present.c, vitrail_dri.c, vitrail_drm_display.c and paired 2D UAPI. Xorg/Wayland consumers have separate ownership.

**Evidence / limits:** Unqualified broad blit.

**Failure modes and oracle:** Wrong sampling, rounding, target corruption. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Color/depth/stencil masked blit
**Operation ID:** `mask` · **Units:** 2D → ISP → PBE

Treat packed channels by mask, not full overwrite. Separate typed depth/stencil from color transfer.

**Implementation anchor:** Gallium resource_copy_region, blit, flush_resource; vitrail_twod.c, vitrail_present.c, vitrail_dri.c, vitrail_drm_display.c and paired 2D UAPI. Xorg/Wayland consumers have separate ownership.

**Evidence / limits:** R119/R120/R123 bounded.

**Failure modes and oracle:** Clobbered depth/stencil outside mask. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Xorg DDX, DRI3 and Present
**Operation ID:** `xorg` · **Units:** 2D → DRM → DISPLAY → FENCE

Allocate ordinary pixmap backing with valid GEM export, fence, persist exact identity through Present; do not silently use Glamor.

**Implementation anchor:** Gallium resource_copy_region, blit, flush_resource; vitrail_twod.c, vitrail_present.c, vitrail_dri.c, vitrail_drm_display.c and paired 2D UAPI. Xorg/Wayland consumers have separate ownership.

**Evidence / limits:** R143 pbuffer/DRI3 physical; full desktop pending.

**Failure modes and oracle:** BadPixmap, visual update missing, lease contention. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Native Wayland EGL/GBM presentation
**Operation ID:** `wayland` · **Units:** DRM → DISPLAY → FENCE

Native wl_buffer/dmabuf import, validate format/modifier, release and frame callback; XWayland not evidence.

**Implementation anchor:** Gallium resource_copy_region, blit, flush_resource; vitrail_twod.c, vitrail_present.c, vitrail_dri.c, vitrail_drm_display.c and paired 2D UAPI. Xorg/Wayland consumers have separate ownership.

**Evidence / limits:** Native Wayland build, physical full session pending.

**Failure modes and oracle:** GBM failure, format mismatch, missing release. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Scanout, modesetting and flip
**Operation ID:** `scanout` · **Units:** DISPLAY → MMU → FENCE

Display engine consumes framebuffer BO until flip/plane retirement; validate stride, mode and active sink independently of GPU.

**Implementation anchor:** Gallium resource_copy_region, blit, flush_resource; vitrail_twod.c, vitrail_present.c, vitrail_dri.c, vitrail_drm_display.c and paired 2D UAPI. Xorg/Wayland consumers have separate ownership.

**Evidence / limits:** Scoped Xorg display evidence; full modes/flip matrix open.

**Failure modes and oracle:** Visible black despite GPU receipts, tearing, wrong VT. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Zero-copy buffer sharing
**Operation ID:** `zero-copy` · **Units:** DISPLAY → MMU → FENCE

Use same backed object end-to-end with compatible layout/fences; prove no CPU or GPU copy with producer-consumer identity.

**Implementation anchor:** Gallium resource_copy_region, blit, flush_resource; vitrail_twod.c, vitrail_present.c, vitrail_dri.c, vitrail_drm_display.c and paired 2D UAPI. Xorg/Wayland consumers have separate ownership.

**Evidence / limits:** Legacy Overlay2 bounded; general paths pending.

**Failure modes and oracle:** Hidden staging copy, reused before release. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.
