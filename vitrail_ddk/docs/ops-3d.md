# Geometry, rasterization and fixed state

## Reading this operation reference as an implementation guide

Every API operation in this catalog changes or consumes a subset of graphics state. The native renderer must derive the effective state at draw time, not simply forward the user's latest API call as a hardware register change. A viewport modification changes coordinate placement; a scissor change restricts writes; a depth function changes sample acceptance; an attachment change may replace the target object and its layout; a shader change can require a different linked resource plan. Changing blend factors should not invalidate an otherwise compatible vertex program, but it may require changing fragment export or pixel backend state. Record these dependencies in the state tracker and test invalidation explicitly.

A single draw joins the topology, transformed geometry, shader semantics, fixed-function controls and memory objects into a transaction. For triangle strips and fans the primitive assembly order matters; degenerates, winding and primitive boundaries cannot be handled as if each input group is an independent triangle list. Lines and points also have different coverage and interpolation rules. If a software frontend expands geometry to triangles, it must verify API-equivalent coverage and report the route accurately rather than claiming native line/point instruction support.

Evidence is strongly state-dependent. A passing triangle that uses a constant color, no depth, no scissor and a tightly packed private target does not establish blending into an alpha-bearing shared target. Extend coverage along one dimension at a time, retain the expected exterior image, and classify the result at the exact execution boundary. See the [polygon walkthrough](polygon-walkthrough.md) for numerical coordinate and interpolation examples and the [ISP/PBE chapter](isp-pbe.md) for depth, stencil, blend and storage contracts.

[Source reference](https://registry.khronos.org/OpenGL/specs/es/2.0/es_full_spec_2.0.pdf) · [Implementation and evidence](polygon-walkthrough.md) · [Interactive hardware atlas](assets/hardware/index.html)

These entries describe operation-level contracts. The API and general architecture are documented separately from the bounded Vitrail implementation and actual SGX535 evidence. Hardware register/command bits are included only when already independently established; a software state name is not itself a hardware register.

## Independent triangles
**Operation ID:** `triangle-list` · **Units:** API → VDM → PDS → USSE → TA → ISP → PBE

Assemble non-overlapping triplets; validate vertex and index byte extents, stride and primitive count. Preserve winding and provoking-vertex semantics through clipping and culling.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** FIRE #3 and R142 physical fixture, subset only.

**Failure modes and oracle:** Wrong coverage, reversed winding, out-of-range index; compare whole COLOR and depth target. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Triangle strips
**Operation ID:** `triangle-strip` · **Units:** API → VDM → TA → ISP

Adjacent triplets reuse vertices and alternate winding; restart and degenerate behavior must remain consistent with API semantics. Validate indexed span before admission.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** API contract; full topology not qualified.

**Failure modes and oracle:** Inverted alternating triangles, excess vertices, clipping errors. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Triangle fans
**Operation ID:** `triangle-fan` · **Units:** API → VDM → TA → ISP

Use a fixed first vertex and ordered remaining pairs; conversion must preserve order and flat-shading semantics.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** API contract; native topology unqualified.

**Failure modes and oracle:** Degenerates, winding and shared center errors. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Points
**Operation ID:** `points` · **Units:** API → VDM → USSE → ISP → PBE

GLES vertex shader writes point size; coverage and point coordinate rules differ from triangles. CPU expansion into triangle transport does not establish native point execution.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Experimental physical expanded geometry only.

**Failure modes and oracle:** Size clamp, point clipping, wrong point coordinates. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glPointParameterf`, `glPointParameterfv`, `glPointParameteri`, `glPointParameteriv`, `glPointSize`. See [complete API index](api-reference.md).

## Lines, strips and loops
**Operation ID:** `lines` · **Units:** API → VDM → TA → ISP → PBE

Line segments have endpoint and coverage rules; clipping and width affect the result. Native topology vs expansion must be explicitly distinguished.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Experimental expanded geometry only.

**Failure modes and oracle:** Missing endpoints, double shared endpoints, subpixel coverage. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glLineStipple`, `glLineWidth`. See [complete API index](api-reference.md).

## Indexed draws
**Operation ID:** `indexed` · **Units:** API → VDM → PDS → MMU

Index width, count, offset and referenced vertex range form a checked read window; bounds and arithmetic checked before DMA.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Bounded physical triangle path.

**Failure modes and oracle:** Out-of-range offset, integer overflow, stale BO. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glDrawElements`, `glDrawRangeElements`, `glMultiDrawElements`. See [complete API index](api-reference.md).

## Vertex attributes and buffers
**Operation ID:** `vertices` · **Units:** API → PDS → USSE → MMU

Bind format, stride, offset and count; stage legal attributes in PA roles, link component semantics. Keep object alive across submission.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Bounded VS routes physically demonstrated.

**Failure modes and oracle:** Misaligned fetch, swizzle, unsupported layout, expired mapping. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glDisableClientState`, `glDisableVertexAttribArray`, `glEnableClientState`, `glEnableVertexAttribArray`, `glInterleavedArrays`, `glVertexAttrib1d`, `glVertexAttrib1dv`, `glVertexAttrib1f`, `glVertexAttrib1fv`, `glVertexAttrib1s`, `glVertexAttrib1sv`, `glVertexAttrib2d`, `glVertexAttrib2dv`, `glVertexAttrib2f`, `glVertexAttrib2fv`, `glVertexAttrib2s`, `glVertexAttrib2sv`, `glVertexAttrib3d`, `glVertexAttrib3dv`, `glVertexAttrib3f`, `glVertexAttrib3fv`, `glVertexAttrib3s`, `glVertexAttrib3sv`, `glVertexAttrib4Nbv`, `glVertexAttrib4Niv`, `glVertexAttrib4Nsv`, `glVertexAttrib4Nub`, `glVertexAttrib4Nubv`, `glVertexAttrib4Nuiv`, `glVertexAttrib4Nusv`, `glVertexAttrib4bv`, `glVertexAttrib4d`, `glVertexAttrib4dv`, `glVertexAttrib4f`, `glVertexAttrib4fv`, `glVertexAttrib4iv`, `glVertexAttrib4s`, `glVertexAttrib4sv`, `glVertexAttrib4ubv`, `glVertexAttrib4uiv`, `glVertexAttrib4usv`, `glVertexAttribPointer`, `glVertexPointer`. See [complete API index](api-reference.md).

## Primitive assembly
**Operation ID:** `primitive-assembly` · **Units:** VDM → TA → ISP

Associate vertex outputs with topology, primitive ordering and screen-space coverage. Preserve draw ordering, adjacency and degenerates.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** General architecture; exact VDM fields partial.

**Failure modes and oracle:** Wrong order, dropped or extra primitive. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glDrawArrays`, `glMultiDrawArrays`. See [complete API index](api-reference.md).

## Viewport and coordinate mapping
**Operation ID:** `viewport` · **Units:** USSE → TA → ISP

Convert clip-space XYZW through perspective divide and viewport mapping; never substitute a smaller viewport for scissor without equivalent coverage.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Physical scoped viewport; R131 negative.

**Failure modes and oracle:** Exterior pixels leak, orientation or W errors. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glViewport`. See [complete API index](api-reference.md).

## Homogeneous clipping
**Operation ID:** `clipping` · **Units:** USSE → TA → ISP

Intersect geometry with clip volume before perspective divide, interpolating new vertices consistently. Preserve W and attribute linkage.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Bounded experimental paths.

**Failure modes and oracle:** Near-plane sign, incorrect interpolation, clipped geometry. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glClipPlane`. See [complete API index](api-reference.md).

## Face culling
**Operation ID:** `culling` · **Units:** TA → ISP

Determine facing from transformed winding and front-face state, then discard configured faces; do not reorder surviving primitives.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Selected physical fixtures; full conformance pending.

**Failure modes and oracle:** All triangles vanish, flipped winding after Y reflection. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glCullFace`, `glFrontFace`. See [complete API index](api-reference.md).

## Scissor and empty rectangles
**Operation ID:** `scissor` · **Units:** API → ISP → 2D → PBE

Use half-open rectangle; R132/R133 private scratch preserves destination then native resolve only within scissor. Empty intersection must issue no draw/copy.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** R132/R133 physical, 589824 pixels in R133, not zero-copy.

**Failure modes and oracle:** Out-of-rect writes; R131 failed exterior oracle; empty state. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glScissor`. See [complete API index](api-reference.md).

## Subpixel raster precision
**Operation ID:** `subpixel` · **Units:** TA → ISP

Coverage is determined by quantized screen-space coordinates and edge rules; evaluate phases independently from shader color.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** R142 64 triangles, 262144 comparisons exact.

**Failure modes and oracle:** Edge cracks, overlap, off-by-one coverage. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Perspective-correct interpolation
**Operation ID:** `interpolation` · **Units:** USSE → PDS → TA → ISP

Carry VS export semantics into FS attributes; perspective interpolation depends on W, coefficients and interpolation mode. Validate pairing and data transport.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** R136 two groups physical; full varying combinations pending.

**Failure modes and oracle:** Lost components, wrong perspective, PA bank mismatch. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Flat and smooth color
**Operation ID:** `flat-color` · **Units:** USSE → PDS → ISP

Use provoking vertex for flat state where API specifies it, or interpolate per-vertex values; match source format and shader outputs.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Bounded color physical fixtures.

**Failure modes and oracle:** Stale exports, incorrect alpha, interpolation seams. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Depth test and writes
**Operation ID:** `depth` · **Units:** ISP → PBE → MMU

Maintain separate depth attachment and compare/write mask; verify Z24X8/Z24S8 typing, clear and retirement. A clear depth value and storage encoding are distinct.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** R119/R120/R123 bounded; R143 preservation.

**Failure modes and oracle:** Wrong Z, stale clear, writing depth while depth mask disabled. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glDepthFunc`, `glDepthMask`. See [complete API index](api-reference.md).

## Depth range and polygon offset
**Operation ID:** `depth-range` · **Units:** TA → ISP → PBE

Convert normalized depth to configured range; polygon offset depends on slope and depth precision. Preserve depth state per draw.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Selected R43 physical offset fixture.

**Failure modes and oracle:** Z-fighting, wrong scaling, unexpected depth overwrite. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glDepthRange`, `glDepthRangef`, `glPolygonOffset`. See [complete API index](api-reference.md).

## Stencil compare, mask and operations
**Operation ID:** `stencil` · **Units:** ISP → PBE

Stencil reference, read mask, function, fail/depth-fail/pass operation and write mask apply per fragment. Packed depth/stencil requires masked preservation.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Bounded packed depth/stencil routes.

**Failure modes and oracle:** Destroying depth on stencil update, wrong operation on depth fail. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glStencilFunc`, `glStencilFuncSeparate`, `glStencilMask`, `glStencilMaskSeparate`, `glStencilOp`, `glStencilOpSeparate`. See [complete API index](api-reference.md).

## Color and alpha blending
**Operation ID:** `blending` · **Units:** ISP → USSE → PBE

Combine source and destination per RGB/alpha blend factors and equation, preserving draw order and native target format. Pre-copy destination if using scratch resolve.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** R44 and R136 scoped physical; not every equation.

**Failure modes and oracle:** Incorrect alpha, reordering transparent geometry, wrong destination. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glBlendColor`, `glBlendEquation`, `glBlendEquationSeparate`, `glBlendFunc`, `glBlendFuncSeparate`. See [complete API index](api-reference.md).

## Per-channel color writes
**Operation ID:** `color-mask` · **Units:** ISP → PBE

Only enabled color channels may update. Must preserve exterior and masked channels even if storage is packed.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Limited physical clear/mask fixtures.

**Failure modes and oracle:** Overwrite disabled channel or alpha. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glColorMask`. See [complete API index](api-reference.md).

## Discard and alpha test
**Operation ID:** `alpha-test` · **Units:** USSE → ISP

Fragment kill or legacy alpha comparison can defer depth writes; no early-depth assumption that ignores discard. Preserve shader order and comparison threshold.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Selected physical alpha-test cases.

**Failure modes and oracle:** Depth written for discarded fragment, wrong threshold. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glAlphaFunc`. See [complete API index](api-reference.md).

## MSAA and coverage masks
**Operation ID:** `multisample` · **Units:** ISP → PBE

Per-sample coverage/storage and resolve are distinct from one-sample rendering. API exposure requires qualified multisample attachment and resolve contracts.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Unqualified.

**Failure modes and oracle:** Wrong sample count, resolve, sample mask; do not advertise. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glSampleCoverage`. See [complete API index](api-reference.md).

## Occlusion and timing queries
**Operation ID:** `queries` · **Units:** ISP → DRM

Accumulate exact API-defined results at the correct stage; retain query lifetime until result available; not-issued must not count. GPU timestamps cannot be substituted with CPU wall clock.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Unqualified.

**Failure modes and oracle:** Stale counters, false result availability, nonmonotonic time. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glBeginQuery`, `glDeleteQueries`, `glEndQuery`, `glGenQueries`, `glGetQueryObjectiv`, `glGetQueryObjectuiv`, `glGetQueryiv`, `glIsQuery`. See [complete API index](api-reference.md).

## Render target lifecycle
**Operation ID:** `render-pass` · **Units:** TA → ISP → PBE → MMU

Clear/load/store semantics, consistent framebuffer dimensions and pitch, attachment dependencies; do not close before producer work retires.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Bounded typed scene contracts physical.

**Failure modes and oracle:** Wrong load/store, read-before-retire, stale attachment. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Color, depth and stencil clear
**Operation ID:** `clear` · **Units:** 2D → ISP → PBE

Full clear may use a qualified native fill or target initialization; partial/masked clears need exact preserving semantics and depth/stencil rules.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** R143 native BGRA color clear, not general masks.

**Failure modes and oracle:** Alpha mismatch, depth corruption, scissor overwritten. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glClear`, `glClearAccum`, `glClearColor`, `glClearDepth`, `glClearDepthf`, `glClearIndex`, `glClearStencil`. See [complete API index](api-reference.md).

## FBO, textures and renderbuffers
**Operation ID:** `framebuffer` · **Units:** API → MMU → PBE

Check completeness: format, dimensions, sample count, level and attachment lifetime. Rebind changes access role; no accidental read/write alias.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Physical bounded FBO and pbuffer paths.

**Failure modes and oracle:** GL_FRAMEBUFFER_INCOMPLETE, invalid level, feedback loop. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glBindFramebuffer`, `glBindRenderbuffer`, `glCheckFramebufferStatus`, `glDeleteFramebuffers`, `glDeleteRenderbuffers`, `glFramebufferRenderbuffer`, `glFramebufferTexture2D`, `glGenFramebuffers`, `glGenRenderbuffers`, `glIsFramebuffer`, `glIsRenderbuffer`, `glRenderbufferStorage`. See [complete API index](api-reference.md).

## Readback and pack layout
**Operation ID:** `readpixels` · **Units:** PBE → 2D → MMU

Wait for the exact producer; validate pack format, alignment and pitch, read only bounded region. Distinguish CPU readback from GPU raster execution.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** R143 official prerequisite read_pixels pass.

**Failure modes and oracle:** Stale pixels, wrong row order, invalid format, premature mapping. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glGetTexImage`, `glReadPixels`. See [complete API index](api-reference.md).

## Flush and finish
**Operation ID:** `flush` · **Units:** API → DRM → FENCE

Flush makes queued work eligible; finish waits for required completion. Do not equate submit return with actual retirement or panel scanout.

**Implementation anchor:** Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.

**Evidence / limits:** Bounded retirement proofs.

**Failure modes and oracle:** Premature signal, unnecessary blocking, uncertain DMA. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glFinish`, `glFlush`. See [complete API index](api-reference.md).
