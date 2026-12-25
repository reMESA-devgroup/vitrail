# 04 — Texture, sampler, framebuffer and copy operations

Pixel backing, API texture views, sampler state and the native descriptor are distinct. Samplers describe wrap, filtering, LOD and comparison; views select format, target and mip ranges. Neither implies a GPU mapping. [Sampler state](../vitrail_sampler_state.c) and [texture binding](../vitrail_texture_binding.c) validate Gallium state, track reference lifetimes and accept bounded backing layouts; they need matching Mesa headers. Native TAG/texture descriptors, stage linkage and shader instructions still require a verified backend.

[vitrail_texture.c](../vitrail_texture.c) implements a CPU-only reference storage contract for upload, readback, writer synchronization and failure/quarantine. Its software sample routine is an offline test component, not a rendering fallback.

## Cube atlas

The [cube helper](../vitrail_cube_atlas.h) lays out six faces with repeated border texels, four cells horizontally and two vertically. This prepares the pixel upload only; the GPU program must handle direction, face selection, projection and atlas coordinates. Layout tests do not establish native seam and LOD behavior.

## Clears

[vitrail_gl_framebuffer_rect.h](../vitrail_gl_framebuffer_rect.h) checks rectangle constraints. [vitrail_color_clear_contract.h](../vitrail_color_clear_contract.h) prepares a color-only clear from authenticated live state, accepts a corresponding retirement receipt, and requires matching generation, access, storage extent and disjoint depth. It neither executes the clear nor authenticates a caller-provided receipt by itself.

## Copies

The [copy plan](../vitrail_copytex_plan.h) checks format, backing, pitch, geometry and orientation. The [copy quad](../vitrail_copytex_quad.h) emits geometry with texture coordinates for the native 3D copy path, not CPU pixels. An admitted sampler, shader, target and actual GPU execution must complete the copy. Separate the dedicated 2D copy/fill pathway from this shader-based operation.

RGBA and BGRA have different channel order. Packed, compressed and floating-point formats must be qualified by format-specific storage, native sampling, output and readback. An allocation or payload-size check alone is not PVRTC conformance. Non-power-of-two support also requires wrap/filter and mip semantics, not just non-power-of-two dimensions.
