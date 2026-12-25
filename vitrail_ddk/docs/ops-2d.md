# 2D engine and desktop composition

## 2D engine responsibilities and safe copy

A copy request describes source and destination surfaces, rectangles, layout and operation semantics. If the underlying allocation aliases, relative offsets and row pitches determine whether writing one destination pixel overwrites a source needed later. Choosing a traversal direction is necessary but may not suffice for arbitrary transformed or differently laid-out aliases; refuse cases outside the verified copy grammar. A clear or fill additionally needs an exact destination format and mask; using a raw full-word fill would be wrong for an operation that must preserve one packed aspect.

The published Linux-derived 2D helper validates a bounded copy/fill grammar on the host. Its numeric packet format is separate from 3D native scene command encoding and is not a raw userspace execution right. The kernel must resolve owned buffers independently, synchronize reads/writes and authenticate retirement. Actual presentation is another stage: exporting an FD is not the same as showing its contents. See [presentation](presentation.md), [kernel execution](kernel-execution.md) and the [2D source guide](https://github.com/reMESA-devgroup/vitrail/tree/vitrail-ng/vitrail-2d/beta-core).

[Primary domain reference](https://docs.kernel.org/gpu/drm-kms.html) · [Domain implementation background](presentation.md) · [Evidence and source methodology](operation-methodology.md) · [Interactive hardware atlas](assets/hardware/index.html)

<a id="op-fill"></a>
## Solid fill
**Operation ID:** `fill` · **Units:** 2D → MMU → FENCE

The published native 2D fill planner constructs the admitted surface and rectangle command grammar using source-derived numeric fields. Actual kernel ownership and retirement remain distinct; alpha-bearing and opaque formats cannot be silently conflated.

**Published source:** [vitrail-2d/beta-core/vitrail_twod.h · remesa_twod_fill_prepare](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-2d/beta-core/vitrail_twod.h).

**Worked example:** A 16×8 rectangle on BGRA8 modifies 128 pixels, 512 logical bytes. A fill of logical red with alpha 0x80 must preserve that alpha representation.

**Verification strategy:** Run test_twod_fill.c; physical compare the exact target rectangle, nonmatching exterior, alpha and retired native receipt.

**Evidence scope:** R143 physical BGRA fill, scoped.

<a id="op-copy"></a>
## Native rectangular copy
**Operation ID:** `copy` · **Units:** 2D → MMU → FENCE

The checked copy producer validates source/destination rectangles, layouts and direction and produces bounded 2D record words. It uses public Linux-derived grammar, not arbitrary 3D packets.

**Published source:** [vitrail-2d/beta-core/vitrail_twod.h · remesa_twod_copy_prepare](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-2d/beta-core/vitrail_twod.h).

**Worked example:** Copy 20×6 at 4 bytes/pixel moves 120 pixels, 480 logical source bytes and 480 destination bytes, using actual row pitch for both.

**Verification strategy:** Run test_public_copy.c for packet/rectangle cases; physically verify nonzero offsets, distinct rows, full comparison and extent refusal.

**Evidence scope:** R118b/R132/R133/R140 physical.

<a id="op-overlap"></a>
## Overlapping copy / directional blit
**Operation ID:** `overlap` · **Units:** 2D → MMU

If source and destination overlap in the same linear allocation, choose traversal order so writes cannot destroy unread source values. Arbitrary alias layouts or scaled overlaps need separate handling; direction is not sufficient for every alias.

**Published source:** [vitrail-2d/beta-core/vitrail_twod.h · remesa_twod_copy_prepare](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-2d/beta-core/vitrail_twod.h).

**Worked example:** Source interval x=[0,32) copied to [8,40) in the same row requires right-to-left processing; the reverse move needs left-to-right.

**Verification strategy:** Construct coordinate-numbered pixels and copy in all four axis directions, including vertical rows. Compare against a reference snapshot rather than in-place CPU loop ordering.

**Evidence scope:** General contract; complete native coverage pending.

<a id="op-clipped-resolve"></a>
## Scissor resolve
**Operation ID:** `clipped-resolve` · **Units:** 2D → PBE → FENCE

The scratch-resolve planner preserves original viewport and derives the clipped copy region. Full snapshot and scoped return copy require matching retirement; a partial resolve cannot discard unaffected destination pixels.

**Published source:** [vitrail-3D/vitrail_scissor_resolve.h · rn_scissor_resolve_plan_build](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_scissor_resolve.h).

**Worked example:** A 64×64 BGRA full snapshot is 16,384 bytes; resolving 35×37 changes 5,180 logical bytes, not the whole target, before any pitch-related traffic.

**Verification strategy:** Check clipped rectangles against an initial patterned surface, including empty/full cases. R132/R133 used two native copies and 3D; call it hardware-assisted, not zero-copy.

**Evidence scope:** R132/R133 physical, two GPU copies.

<a id="op-scaled-blit"></a>
## Scaled or filtered blit
**Operation ID:** `scaled-blit` · **Units:** 2D → TEX → USSE

A scaled blit maps destination coordinates into a different source sampling lattice. A same-size copy rectangle planner does not establish interpolation or overlap semantics for a scale/flip.

**Published source:** [vitrail-3D/vitrail_blit_rect.h](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_blit_rect.h).

**Worked example:** A 2×2 source expanded to 4×4 by nearest would replicate each source texel to a 2×2 block under the stated ideal mapping; linear filtering produces different interior values.

**Verification strategy:** Test magnification and minification with distinct corners, flipped axes, offsets and alias. Reject unqualified scaling instead of silently using a same-size copy.

**Evidence scope:** Unqualified broad blit.

<a id="op-mask"></a>
## Color/depth/stencil masked blit
**Operation ID:** `mask` · **Units:** 2D → ISP → PBE

The published mask enum distinguishes complete word, low 24 and high 8-bit transfers. The kernel must pair it with the actual packed aspect format; depth-only and stencil-only paths retain the other field.

**Published source:** [vitrail-2d/beta-core/vitrail_copy.h · remesa_copy_mask](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-2d/beta-core/vitrail_copy.h).

**Worked example:** Old 0xAA112233 and incoming 0xBB445566: low24 copy yields 0xAA445566, high8 copy yields 0xBB112233.

**Verification strategy:** Test exact packed words and untouched surroundings on source and destination across R119/R120/R123 scoped methods. Do not generalize mask enum into native format bits.

**Evidence scope:** R119/R120/R123 bounded.

<a id="op-xorg"></a>
## Xorg DDX, DRI3 and Present
**Operation ID:** `xorg` · **Units:** 2D → DRM → DISPLAY → FENCE

A DDX handles drawable storage and import/export, while DRI3 exchanges buffers and Present schedules display and tracks consumption. Successful rendering in a private BO is not successful window presentation.

**Architecture reference:** [presentation.md](presentation.md).

**Worked example:** A depth-24 pixmap may use four bytes per pixel; a 1280×800 image at pitch 5120 contains 4,096,000 bytes, not 3,072,000.

**Verification strategy:** Exercise R143 pbuffer export/readback and controlled Present with distinct frames, correlate pixmap/FD/serial/idle. VAIO physical desktop qualification remains separate.

**Evidence scope:** R143 pbuffer/DRI3 physical; full desktop pending.

<a id="op-wayland"></a>
## Native Wayland EGL/GBM presentation
**Operation ID:** `wayland` · **Units:** DRM → DISPLAY → FENCE

Native Wayland/EGL/GBM requires a compatible buffer importer, producer synchronization, compositor rendering and KMS scanout. A Wayland connection or Xwayland client is not native GPU composition evidence.

**Architecture reference:** [presentation.md](presentation.md).

**Worked example:** A compositor that accepts format A with modifier X cannot safely import the same four-byte layout as modifier Y just because dimensions agree.

**Verification strategy:** Run an actual native Wayland client with changing colored frames and prove native GPU retire plus compositor consumer result and release. The broad session remains pending.

**Evidence scope:** Native Wayland build, physical full session pending.

<a id="op-scanout"></a>
## Scanout, modesetting and flip
**Operation ID:** `scanout` · **Units:** DISPLAY → MMU → FENCE

The display controller reads its own configured memory surface and timing. Rendering, KMS modeset, plane assignment, present latch and scanout release are separate events; preserve the original display state during qualification.

**Architecture reference:** [platform-poulsbo.md](platform-poulsbo.md).

**Worked example:** At 60 Hz an ideal frame interval is 16.67 ms; an updated BO received after the latch can wait until a subsequent display opportunity.

**Verification strategy:** Compare actual display modes, monitor frame identity and old-buffer retirement; do not release the old scanout surface solely on rendering completion.

**Evidence scope:** Scoped Xorg display evidence; full modes/flip matrix open.

<a id="op-zero-copy"></a>
## Zero-copy buffer sharing
**Operation ID:** `zero-copy` · **Units:** DISPLAY → MMU → FENCE

Zero-copy describes an end-to-end path where the producer's original decoded/rendered allocation becomes the consumer's image without an intermediate pixel copy. DMA-BUF alone proves sharing, not the absence of staging.

**Architecture reference:** [msvdx.md](msvdx.md).

**Worked example:** For 1280×720 tight NV12, copying to another full image would move 1,382,400 source plus 1,382,400 destination logical bytes; direct sharing avoids that specific data copy.

**Verification strategy:** Trace actual buffer identity, format/plane offsets, fences and consumer release. The legacy Overlay2 zero-copy scope does not establish every 3D/app path.

**Evidence scope:** Legacy Overlay2 bounded; general paths pending.
