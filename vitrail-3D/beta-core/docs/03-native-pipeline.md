# 03 — Draw dispatch, tiling, rasterization and pixel output

PowerVR tile-based deferred rendering organizes geometry into regions and resolves opaque visibility before shading where semantics permit. Blending, discard, depth output and stencil impose ordering dependencies. Do not infer a universal tile dimension or exact scheduling for every SGX revision.

~~~mermaid
flowchart TD
 D[Validated draw + state] --> V[Vertex fetch / PDS]
 V --> U[USSE vertex shader]
 U --> M[MTE clip, assemble, viewport]
 M --> T[TA tiles and parameter memory]
 T --> I[ISP coverage, depth and stencil]
 I --> F[PDS + USSE fragment shader]
 F --> S[Texture sampling / blend]
 S --> P[PBE target write]
 P --> C[Retirement and visibility]
 C --> X[Readback or presentation]
~~~

The diagram is functional rather than cycle-exact. Operations may be ordered differently depending on hardware and state.

## VDM

Indexed drawing references an index and input buffer, topology, shader task and formats. Non-indexed draws use a bounded consecutive range. Preserve winding and provoking vertex, and refuse unknown topology. Point/line expansion into triangles needs independent coverage, width, endpoint and interpolation qualification; expansion alone is not proof of native point/line support.

## MTE and viewport

Homogeneous clip checks compare coordinates against W. Clipping can introduce new vertices before perspective division. The viewport maps normalized coordinates to pixel space, accounting for drawable origin. Scissor restricts coverage and is not a viewport change.

## TA and DPM

The tiler organizes transformed primitive data and lists by tile. DPM provides parameter storage with an allocator and lifetime. The scene writer must validate all resources and retain their ownership; a completed TA does not mean the final color/depth stores are complete.

## ISP and shader visibility

Coverage, depth compare, stencil, updating and write masks are separate state. A color-only clear must not change depth or stencil. Blend must respect source/destination factors, RGB/alpha differences and ordering. Use a fragment shader only when the full texture, alpha/discard, varying and output state is admitted.

## PBE and render passes

PBE writes final color into the selected format and pitch. [vitrail_render_pass.c](../vitrail_render_pass.c) models load/preserve/discard, a pending ticket, completion and publication. Its synthetic completion tests are not native fences. Actual target store, resource generation and consumer visibility are separate proofs.

## Qualification

Start with one opaque triangle on a privately owned surface. Check color, depth and untouched exterior; progressively qualify RGB interpolation, overlapping depth tests, viewport/scissor/clipping, texture wrap/filter/mips, blending/discard and packed depth/stencil aspects. Preserve exact output and object identity on each experiment. Only then qualify display sharing. The full rev121 VDM/TA/ISP/PBE producers and USSE/PDS task grammars are not in this public source selection.
