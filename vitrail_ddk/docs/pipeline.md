# Tile pipeline and command streams

SGX implements tile-based rendering. Vertex/index programs and scene control lead to Tile Accelerator (TA) work, parameter memory, raster/depth state and finally pixel writeback via the pixel backend. The local project models the command stream as a bounded typed job rather than unvalidated register writes.

## Source map

- TA: vitrail_ta_scene.c, vitrail_ta_index.c, vitrail_ta_scalar.c, vitrail_ta_zclear.c.
- Target/depth: vitrail_render_target.c, vitrail_depth_scene_image.c, vitrail_render_pass.c, vitrail_resource_layout.h.
- Metadata: include/remesa/scene_packet.h, scene_layout.h, scene_control_words.h, scene_dpm.h, render_scene_uapi.h.
- Kernel: remesa_scene_service.c, remesa_scene_backend_abi.c, remesa_gem_scene_ta.h, remesa_gem_scene_states.h, remesa_gem_scene_job.h.
- Transport: draw_packet.c, vitrail_native_draw_plan.c, vitrail_retained_transport.c, kernel/remesa_retained_submit.c.

The R133 generic scene packet validator has explicit owner, control schema, resource/role, dimensions and pitch checks. In that particular packet class width/height are >=16 and <2048; matching color/depth pitch and alignment are software admission constraints, not stated maximum silicon limits. Some prepare-only/deep-only profiles are diagnostic and explicitly do not submit hardware work.

Valid scene ≠ retired scene ≠ correct pixels ≠ visible window. R131 retired a real scene but changed 1,049 exterior pixels; the result remained a failure. A draw can be safely rejected prior to GPU when a state is unqualified. Clear state, texture, primitive, blend, depth/stencil, viewport, scissor, shader exports and backing storage must agree with the admitted route.

## Command stream reference status

Start with the [R140 compact scene metadata binary grammar](binary-reference.md). It documents the software serializer byte by byte; VDM/TA/ISP/PBE hardware formats still need field-level evidence.

A complete DDK command-stream reference requires a revision-specific grammar, opcode/length/field layout, permitted values, alignment, source of physical addresses, MMU/ownership, synchronization, negative examples and actual hardware results. The file map and verified narrow scene packet are not a complete SGX TA/ISP/PBE specification. Publish only facts supported by a licensed source or independently verified observation; distinguish technical inference and unknown fields.

Keep FIRE #3 and the stable rasterizer unchanged. Validate one new state with exact metadata, positive/negative tests, actual receipt and whole-target oracle before advancing. On uncertain submission preserve refs and stop; no false retry or timeout inflation.

## Divide scene construction into independent objects

A robust native renderer separates the API state snapshot from the final device command bytes. The first object identifies exactly which draw is requested. The next stage computes shader linkage, authorized vertex/index spans, target extents and fixed state. Then a revision-specific producer serializes executable records and relocates only retained, validated mappings. The kernel independently understands enough of the admitted profile to enforce all access windows, object roles and execution constraints rather than accepting an opaque stream.

A scene that covers a 1280 × 800 RGBA8 image must account for at least 4,096,000 bytes of tightly packed color storage, plus depth/stencil where used. This does not include parameter storage, background state, shader buffers or partial tile state. If pitch is 5,184 bytes, the final exclusive byte of the same rectangle starting at zero is 799 × 5,184 + 5,120 = 4,147,136, not 4,096,000. If the BO is only the tightly packed size, the proposed rendering footprint exceeds it. The same type of checked arithmetic is required for parameter-memory windows after the actual target grammar is established.

During tile processing the hardware references intermediate geometry and per-tile state. Resource lifetimes must survive from command issue to actual retirement of every stage that uses them. A TA-specific status event does not guarantee that the PBE has stored all output or that the previous render target can be released. Where hardware provides ambiguous or incomplete observations, the backend must keep the affected objects reserved and move to a qualified recovery path.

## Example of command admission versus hardware behavior

A software schema can admit dimensions and pitch, a valid list of owned IDs, and a recognized operation class without proving that a hardware record encodes the intended primitive. The negative tests therefore comprise several independent categories: syntactically invalid metadata; missing/stale objects; arithmetic overflow; disallowed permissions or alias; unknown instructions or fields; and actual device faults. The first categories can be validated in host and kernel models. Hardware execution needs a separately justified command corpus, known-good reference and independently checked output.

The historical R131 observation (native retirement but 1,049 exterior pixels changed) is a concrete counterexample to interpreting retirement as visual success. A target sentinel outside the intended scissor region is a useful check because an all-uniform framebuffer could conceal an unintended full-target write. Use [ISP and PBE](isp-pbe.md) for the sample-stage semantics and [kernel execution](kernel-execution.md) for failure and lifetime boundaries.
