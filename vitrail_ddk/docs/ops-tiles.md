# Tile, memory and execution control

## Resource pressure during scene construction

Tiling translates transformed geometry into references consumed later; it is a finite-buffer problem even when the color framebuffer itself is small. Parameter storage and rendering resources must stay retained across the actual tiler-to-renderer dependency. Count allocation bytes, live scenes and measured storage high-water marks separately. A clear-only scene, geometry-heavy scene and shader-heavy scene stress different domains. A policy that fixes a pressure failure by increasing an arbitrary software capacity without validating ownership can simply move the fault to another stage.

A coherent backend applies backpressure before exceeding memory and retains resources across uncertain execution. Closing a batch should respect dependencies such as attachment changes, texture reads from previous outputs and blending ordering. A native job that reaches TA completion does not prove that later pixel work is done; the resource release predicate must be tied to its last actual access stage. See [tile pipeline](pipeline.md), [ISP/PBE](isp-pbe.md) and [kernel execution](kernel-execution.md). The register definitions and event names identify numerical fields, not an independently verified DPM recovery protocol.

[Source reference](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/vertex-processing.html) · [Implementation and evidence](pipeline.md) · [Interactive hardware atlas](assets/hardware/index.html)

These entries describe operation-level contracts. The API and general architecture are documented separately from the bounded Vitrail implementation and actual SGX535 evidence. Hardware register/command bits are included only when already independently established; a software state name is not itself a hardware register.

## VDM command stream
**Operation ID:** `vdm` · **Units:** VDM → PDS → TA

Own index/vertex data windows, primitive mode, control records and termination; exact VDM opcode grammar is a major DDK gap.

**Implementation anchor:** Typed draw/scene and kernel: vitrail_ta_scene.c, vitrail_ta_index.c, vitrail_render_pass.c, remesa_scene_service.c, remesa_scene_backend_abi.c. The source maps do not establish all hardware opcodes.

**Evidence / limits:** Typed software metadata established; hardware grammar partial.

**Failure modes and oracle:** Invalid command length, wrong index count, no geometry. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Tile Accelerator
**Operation ID:** `ta` · **Units:** TA → DPM → MMU

Assign transformed primitives to relevant tiles; parameter lists and geometry must remain backed until the renderer consumes them.

**Implementation anchor:** Typed draw/scene and kernel: vitrail_ta_scene.c, vitrail_ta_index.c, vitrail_render_pass.c, remesa_scene_service.c, remesa_scene_backend_abi.c. The source maps do not establish all hardware opcodes.

**Evidence / limits:** General TBDR architecture; physical scene results.

**Failure modes and oracle:** Empty lists, DPM exhaustion, wrong region. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Parameter buffer & tile lists
**Operation ID:** `parameter-buffer` · **Units:** TA → DPM → MMU → ISP

Intermediate geometry and lists live in system memory; allocate and retire exact ranges, no reuse prior to completion.

**Implementation anchor:** Typed draw/scene and kernel: vitrail_ta_scene.c, vitrail_ta_index.c, vitrail_render_pass.c, remesa_scene_service.c, remesa_scene_backend_abi.c. The source maps do not establish all hardware opcodes.

**Evidence / limits:** Vendor general architecture and bounded scene fixtures.

**Failure modes and oracle:** Overflow, stale tile pointer, memory pressure. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Image Synthesis Processor
**Operation ID:** `isp` · **Units:** ISP → TA → USSE

Consume tile primitive lists, determine covered/visible fragments and depth/stencil behavior before shading where legal.

**Implementation anchor:** Typed draw/scene and kernel: vitrail_ta_scene.c, vitrail_ta_index.c, vitrail_render_pass.c, remesa_scene_service.c, remesa_scene_backend_abi.c. The source maps do not establish all hardware opcodes.

**Evidence / limits:** General vendor architecture; partial hardware fields.

**Failure modes and oracle:** No depth write, wrong coverage, invalid state. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Pixel Back End
**Operation ID:** `pbe` · **Units:** PBE → MMU → FENCE

Write qualified color/depth output into target layout; preserve untouched channels and exterior, then signal completion by paired contract.

**Implementation anchor:** Typed draw/scene and kernel: vitrail_ta_scene.c, vitrail_ta_index.c, vitrail_render_pass.c, remesa_scene_service.c, remesa_scene_backend_abi.c. The source maps do not establish all hardware opcodes.

**Evidence / limits:** FIRE #3 and many scoped physical tests.

**Failure modes and oracle:** Wrong pitch, swizzle, alpha, stale buffer. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Dynamic parameter memory
**Operation ID:** `dpm` · **Units:** DPM → TA → MMU

Account bounded intermediate pages and scene occupancy. Backpressure prevents exhausted parameter storage; live telemetry is not established in current driver.

**Implementation anchor:** Typed draw/scene and kernel: vitrail_ta_scene.c, vitrail_ta_index.c, vitrail_render_pass.c, remesa_scene_service.c, remesa_scene_backend_abi.c. The source maps do not establish all hardware opcodes.

**Evidence / limits:** Typed software metadata; silicon field/telemetry gap.

**Failure modes and oracle:** Out-of-memory, timeout, lost ownership. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Scene construction and termination
**Operation ID:** `scene` · **Units:** VDM → TA → ISP → PBE → DRM

Construct typed roles and command metadata; include owner/generation, target extents, shader records, state and exactly validated ranges.

**Implementation anchor:** Typed draw/scene and kernel: vitrail_ta_scene.c, vitrail_ta_index.c, vitrail_render_pass.c, remesa_scene_service.c, remesa_scene_backend_abi.c. The source maps do not establish all hardware opcodes.

**Evidence / limits:** R140 software grammar; physical scene profiles.

**Failure modes and oracle:** Malformed record, not-issued, stalls, reset. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Register access discipline
**Operation ID:** `register-map` · **Units:** DRM → MMU → TA → ISP

Distinguish MMIO addresses from ioctl offsets. Record revision, width, mask, reset value if known, access and provenance. Never guess writes.

**Implementation anchor:** Typed draw/scene and kernel: vitrail_ta_scene.c, vitrail_ta_index.c, vitrail_render_pass.c, remesa_scene_service.c, remesa_scene_backend_abi.c. The source maps do not establish all hardware opcodes.

**Evidence / limits:** Read-only identity and partial public definitions.

**Failure modes and oracle:** Chipset hang; invalid register access. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Initialization and context reset
**Operation ID:** `init` · **Units:** DRM → MMU → DPM → TA → ISP

Establish single PCI owner, clocks, memory mappings, validated engine configuration, then permit bounded work. Unknown sequence fields remain unresolved.

**Implementation anchor:** Typed draw/scene and kernel: vitrail_ta_scene.c, vitrail_ta_index.c, vitrail_render_pass.c, remesa_scene_service.c, remesa_scene_backend_abi.c. The source maps do not establish all hardware opcodes.

**Evidence / limits:** Qualified control paths only.

**Failure modes and oracle:** Black screen, global halt, loss of DMA ownership. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.
