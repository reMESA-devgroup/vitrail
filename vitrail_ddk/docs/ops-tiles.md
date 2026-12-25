# Tile, memory and execution control

## Resource pressure during scene construction

Tiling translates transformed geometry into references consumed later; it is a finite-buffer problem even when the color framebuffer itself is small. Parameter storage and rendering resources must stay retained across the actual tiler-to-renderer dependency. Count allocation bytes, live scenes and measured storage high-water marks separately. A clear-only scene, geometry-heavy scene and shader-heavy scene stress different domains. A policy that fixes a pressure failure by increasing an arbitrary software capacity without validating ownership can simply move the fault to another stage.

A coherent backend applies backpressure before exceeding memory and retains resources across uncertain execution. Closing a batch should respect dependencies such as attachment changes, texture reads from previous outputs and blending ordering. A native job that reaches TA completion does not prove that later pixel work is done; the resource release predicate must be tied to its last actual access stage. See [tile pipeline](pipeline.md), [ISP/PBE](isp-pbe.md) and [kernel execution](kernel-execution.md). The register definitions and event names identify numerical fields, not an independently verified DPM recovery protocol.

[Primary domain reference](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/vertex-processing.html) · [Domain implementation background](pipeline.md) · [Evidence and source methodology](operation-methodology.md) · [Interactive hardware atlas](assets/hardware/index.html)

<a id="op-vdm"></a>
## VDM command stream
**Operation ID:** `vdm` · **Units:** VDM → PDS → TA

The public semantic draw packet keeps projected vertices and indices separate from target-native VDM execution. Native VDM grammar must define primitive kind, index/vertex descriptors, task references and termination without using software structure IDs as opcodes.

**Published source:** [vitrail-3D/beta-core/include/remesa/draw_packet.h · remesa_draw_packet](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/include/remesa/draw_packet.h).

**Worked example:** Three U16 indices occupy six bytes; a software draw record contains additional counts and positions. Neither byte length says how many native VDM words are required.

**Verification strategy:** Validate counts, spans and topology in the published host model; require independently authorized VDM encoding and physical linked output before submission.

**Evidence scope:** Typed software metadata established; hardware grammar partial.

<a id="op-ta"></a>
## Tile Accelerator
**Operation ID:** `ta` · **Units:** TA → DPM → MMU

TA bins transformed geometry into intermediate screen regions. Bounding rectangles estimate potentially affected tiles but an actual tile list must represent valid primitive membership, state and resource bounds.

**Architecture reference:** [pipeline.md](pipeline.md).

**Worked example:** In a hypothetical 32×32 grid, 1280×800 gives 40×25=1,000 tile positions; this illustrates the arithmetic only, not a measured SGX535 tile dimension.

**Verification strategy:** Vary primitive extent and overlap at constant output area; compare full image and retained parameter resources. Tile dimension, list grammar and TA counters require specific evidence.

**Evidence scope:** General TBDR architecture; physical scene results.

<a id="op-parameter-buffer"></a>
## Parameter buffer & tile lists
**Operation ID:** `parameter-buffer` · **Units:** TA → DPM → MMU → ISP

The parameter buffer retains intermediate geometry and tile references between the tiler and subsequent rendering work. Capacity cannot be estimated solely by framebuffer bytes because references increase with primitive coverage and scene organization.

**Architecture reference:** [gpu-architecture.md](gpu-architecture.md).

**Worked example:** If a mathematical primitive overlaps four tiles, a conceptual tile list needs up to four references; actual SGX list entry size is unknown and must not be assumed.

**Verification strategy:** Test increasing geometry and tile intersections under a fixed target, distinguish explicit pressure refusal from issued errors, and retain intermediate BOs until qualified final retirement.

**Evidence scope:** Vendor general architecture and bounded scene fixtures.

<a id="op-isp"></a>
## Image Synthesis Processor
**Operation ID:** `isp` · **Units:** ISP → TA → USSE

The ISP functional stage determines coverage and visibility with depth/stencil state before eligible fragment shading. Alpha discard and blending impose dependencies; public architectural responsibilities do not determine exact hardware register fields.

**Architecture reference:** [isp-pbe.md](isp-pbe.md).

**Worked example:** For projected triangle A=(0,0),B=(4,0),C=(0,4), sample P=(1,1) gives positive edge values 4,8,4. Shared-edge equality needs the agreed rule.

**Verification strategy:** Use overlapping depth, scissor, stencil and discard separately; compare sample locations, both packed aspects and exterior guards after actual completion.

**Evidence scope:** General vendor architecture; partial hardware fields.

<a id="op-pbe"></a>
## Pixel Back End
**Operation ID:** `pbe` · **Units:** PBE → MMU → FENCE

The pixel backend stores logical shader results into an attachment representation. Destination format, stride, offset, store direction and masks must correspond to the actual mapping; native PBE words remain a separate unknown grammar.

**Architecture reference:** [isp-pbe.md](isp-pbe.md).

**Worked example:** A 64×64 BGRA8 target with 320-byte pitch reaches byte 63×320+256=20,416 exclusive, not 16,384. Logical red must land in its defined byte.

**Verification strategy:** Compare color/alpha, padding and packed depth/stencil across target formats; retirement with unexpected bytes is failure, not PBE qualification.

**Evidence scope:** FIRE #3 and many scoped physical tests.

<a id="op-dpm"></a>
## Dynamic parameter memory
**Operation ID:** `dpm` · **Units:** DPM → TA → MMU

Dynamic parameter resources need accounted capacity and lifetimes across TA/render stages. Historical large full-buffer clearing was costly; reuse requires proven ownership, no stale visibility and final retirement. Exact DPM silicon telemetry is unresolved.

**Architecture reference:** [performance-and-errata.md](performance-and-errata.md).

**Worked example:** Two 32 MiB buffers total 67,108,864 bytes; clearing both four times/s would write 256 MiB/s before cache/bus overhead.

**Verification strategy:** Record actual allocations, high-water marks and clear time under matched physical workloads; test memory exhaustion, cross-client isolation and ambiguity without raising an arbitrary cap.

**Evidence scope:** Typed software metadata; silicon field/telemetry gap.

<a id="op-scene"></a>
## Scene construction and termination
**Operation ID:** `scene` · **Units:** VDM → TA → ISP → PBE → DRM

Typed scene preparation resolves metadata into owned resources under kernel validation. Keep software roles, exact spans, admitted operation profile and stage lifetime together; metadata length is not native hardware list termination.

**Published source:** [vitrail-krn/review/remesa_gem_scene_packet.inc](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-krn/review/remesa_gem_scene_packet.inc).

**Worked example:** Historical software compact metadata size 144+24U+32W bytes; U=2 and W=1 gives 224 bytes, not proof of a 224-byte VDM stream.

**Verification strategy:** Validate unknown schema, missing binding, wrong owner and invalid ranges before issue; compare exact pixels and matched completion for the admitted scene profile.

**Evidence scope:** R140 software grammar; physical scene profiles.

<a id="op-register-map"></a>
## Register access discipline
**Operation ID:** `register-map` · **Units:** DRM → MMU → TA → ISP

The event decoder interprets public status field snapshots in software without touching hardware. Keep register-space offset, field identity and read/write safety separate; raw events cannot authorize an arbitrary live access.

**Published source:** [vitrail-3D/beta-core/regs/vitrail_sgx535_event_fields.h · vitrail_sgx535_decode_events](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/regs/vitrail_sgx535_event_fields.h).

**Worked example:** A 32 KiB aligned MMIO window has 8,192 numerical 32-bit locations, not necessarily 8,192 implemented or safe-to-read registers.

**Verification strategy:** Run test_event_fields.c and published-header comparison; any physical observed register access must occur through the known owner and separately qualified contract.

**Evidence scope:** Read-only identity and partial public definitions.

<a id="op-init"></a>
## Initialization and context reset
**Operation ID:** `init` · **Units:** DRM → MMU → DPM → TA → ISP

The device owner establishes power, mappings, queues and safe interrupt state before admitting work; exact hardware boot order is target-dependent. A valid PCI identity alone does not prove a working SGX execution backend.

**Architecture reference:** [bringup-manual.md](bringup-manual.md).

**Worked example:** A new context generation after a recovery boot must not accept a completion receipt from its predecessor even if the same numerical object IDs are reused.

**Verification strategy:** Verify exact target identity and known-good reference rendering after initialization/resume; refuse unsupported revisions, preserving original boot recovery and separate video ownership.

**Evidence scope:** Qualified control paths only.
