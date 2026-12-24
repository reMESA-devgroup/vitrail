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
