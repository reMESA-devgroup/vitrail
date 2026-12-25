# Geometry, rasterization and fixed state

## Reading this operation reference as an implementation guide

Every API operation in this catalog changes or consumes a subset of graphics state. The native renderer must derive the effective state at draw time, not simply forward the user's latest API call as a hardware register change. A viewport modification changes coordinate placement; a scissor change restricts writes; a depth function changes sample acceptance; an attachment change may replace the target object and its layout; a shader change can require a different linked resource plan. Changing blend factors should not invalidate an otherwise compatible vertex program, but it may require changing fragment export or pixel backend state. Record these dependencies in the state tracker and test invalidation explicitly.

A single draw joins the topology, transformed geometry, shader semantics, fixed-function controls and memory objects into a transaction. For triangle strips and fans the primitive assembly order matters; degenerates, winding and primitive boundaries cannot be handled as if each input group is an independent triangle list. Lines and points also have different coverage and interpolation rules. If a software frontend expands geometry to triangles, it must verify API-equivalent coverage and report the route accurately rather than claiming native line/point instruction support.

Evidence is strongly state-dependent. A passing triangle that uses a constant color, no depth, no scissor and a tightly packed private target does not establish blending into an alpha-bearing shared target. Extend coverage along one dimension at a time, retain the expected exterior image, and classify the result at the exact execution boundary. See the [polygon walkthrough](polygon-walkthrough.md) for numerical coordinate and interpolation examples and the [ISP/PBE chapter](isp-pbe.md) for depth, stencil, blend and storage contracts.

[Primary domain reference](https://registry.khronos.org/OpenGL/specs/es/2.0/es_full_spec_2.0.pdf) · [Domain implementation background](polygon-walkthrough.md) · [Evidence and source methodology](operation-methodology.md) · [Interactive hardware atlas](assets/hardware/index.html)

<a id="op-triangle-list"></a>
## Independent triangles
**Operation ID:** `triangle-list` · **Units:** API → VDM → PDS → USSE → TA → ISP → PBE

A list groups consecutive vertices or indices in triples. The host packet snapshots projected XYZW and indices; native setup separately lowers attributes and obtains the complete vertex window. A malformed trailing primitive or illegal buffer index cannot advance native issue.

**Published source:** [vitrail-3D/beta-core/draw_packet.c · remesa_draw_packet_build](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/draw_packet.c).

**Worked example:** Indices 0,1,2,2,3,0 encode two triangles; a U16 index image is 12 bytes. On a 32-byte vertex layout four records occupy 128 bytes.

**Verification strategy:** Use two differently colored adjacent triangles in a 64×64 target and vary one winding. Examine the shared diagonal, exterior sentinel and a rejected out-of-range index.

**Evidence scope:** FIRE #3 and R142 physical fixture, subset only.

<a id="op-triangle-strip"></a>
## Triangle strips
**Operation ID:** `triangle-strip` · **Units:** API → VDM → TA → ISP

After the first triangle, each added index contributes one primitive; alternate the first two vertices to retain consistent winding. Degenerate triples remain in the assembly sequence but have no area. There is no published independent native strip producer in the current selection.

**Architecture reference:** [polygon-walkthrough.md](polygon-walkthrough.md).

**Worked example:** Five vertices produce triples (0,1,2), (2,1,3), (2,3,4); explicit expansion would require nine index entries.

**Verification strategy:** Compare a strip and an equivalent triangle list with back-face culling. Flip front-face state and use a zero-area connector; neither winding nor primitive position may shift.

**Evidence scope:** API contract; full topology not qualified.

<a id="op-triangle-fan"></a>
## Triangle fans
**Operation ID:** `triangle-fan` · **Units:** API → VDM → TA → ISP

Keep the first vertex as the pivot; the next edge pair generates each triangle. The selected flat-shading/provoking rule must be applied before re-encoding in an independent list if native fan support is missing.

**Architecture reference:** [polygon-walkthrough.md](polygon-walkthrough.md).

**Worked example:** Five indices produce (0,1,2), (0,2,3), (0,3,4); the pivot participates three times, not as three separate source vertices.

**Verification strategy:** Color the outer vertices individually, compare coverage and attribute continuity across radial edges, and verify a repeated outer vertex generates no area.

**Evidence scope:** API contract; native topology unqualified.

<a id="op-points"></a>
## Points
**Operation ID:** `points` · **Units:** API → VDM → USSE → ISP → PBE

Point size and center determine sample coverage; GLES point-coordinate generation is not equivalent to an ordinary triangle varying unless the expansion preserves those semantics. The prior CPU geometry expansion is a bounded transport route, not proof of native point commands.

**Architecture reference:** [isp-pbe.md](isp-pbe.md).

**Worked example:** A 1-pixel point centered at (10.5,12.5) is expected to select one sample in a suitable unclipped single-sample case; changing size alters its coverage square.

**Verification strategy:** Vary points between image center and clip boundary, test size 1 and larger values with a point-coordinate shader. Compare coverage count and orientation separately.

**Evidence scope:** Experimental physical expanded geometry only.

**Related API entries:** `glPointParameterf`, `glPointParameterfv`, `glPointParameteri`, `glPointParameteriv`, `glPointSize`. See the [core API index](api-reference.md).

<a id="op-lines"></a>
## Lines, strips and loops
**Operation ID:** `lines` · **Units:** API → VDM → TA → ISP → PBE

Independent lines use disjoint endpoint pairs; strips reuse adjoining vertices and loops add the closing edge. Endpoint/diamond rules make exact sample coverage different from arbitrary thin triangles. Separate geometric expansion from a future qualified native line command.

**Architecture reference:** [polygon-walkthrough.md](polygon-walkthrough.md).

**Worked example:** Four vertices make two GL_LINES segments, three GL_LINE_STRIP segments or four GL_LINE_LOOP segments.

**Verification strategy:** Use different colors on endpoints and test horizontal, vertical, diagonal and closing edges; check clipped endpoints and double-hit joints.

**Evidence scope:** Experimental expanded geometry only.

**Related API entries:** `glLineStipple`, `glLineWidth`. See the [core API index](api-reference.md).

<a id="op-indexed"></a>
## Indexed draws
**Operation ID:** `indexed` · **Units:** API → VDM → PDS → MMU

The published index planner reads 1-, 2- or 4-byte elements by their input width, checks the supplied count against available bytes and applies signed bias in widened arithmetic. It keeps actual min/max of resolved IDs and its 768-element limit is software policy, not silicon capability.

**Published source:** [vitrail-3D/beta-core/vitrail_hre_index.h · remesa_hre_index_plan](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_hre_index.h).

**Worked example:** U16 [4,6,5] with bias -4 yields [0,2,1], min 0, max 2; six input bytes are required. Bias -5 would make the first resolved index negative and must fail.

**Verification strategy:** Test a six-byte buffer and a five-byte truncation, positive/negative bias, maximum raw index and undersized bounds before any shader execution.

**Evidence scope:** Bounded physical triangle path.

**Related API entries:** `glDrawElements`, `glDrawRangeElements`, `glMultiDrawElements`. See the [core API index](api-reference.md).

<a id="op-vertices"></a>
## Vertex attributes and buffers
**Operation ID:** `vertices` · **Units:** API → PDS → USSE → MMU

Compute each enabled attribute's first and last byte from offset, referenced index interval, stride and element size. The named helper specifically checks an eight-byte window for its bounded vertex consumer, with signed-coordinate limits; general vertex layouts require independent checking.

**Published source:** [vitrail-3D/beta-core/vitrail_hre_index.h · remesa_hre_vertex_span](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_hre_index.h).

**Worked example:** For its eight-byte window, base 16, stride 32 and IDs 0…2 read offsets 16 through 87, length 72; BO size 87 is insufficient.

**Verification strategy:** Place different data in padding; move the second attribute's offset and check actual mapped bytes independently. A direct-mapped vertex-cache collision must be a miss rather than reuse.

**Evidence scope:** Bounded VS routes physically demonstrated.

**Related API entries:** `glDisableClientState`, `glDisableVertexAttribArray`, `glEnableClientState`, `glEnableVertexAttribArray`, `glInterleavedArrays`, `glVertexAttrib1d`, `glVertexAttrib1dv`, `glVertexAttrib1f`, `glVertexAttrib1fv`, `glVertexAttrib1s`, `glVertexAttrib1sv`, `glVertexAttrib2d`, `glVertexAttrib2dv`, `glVertexAttrib2f`, `glVertexAttrib2fv`, `glVertexAttrib2s`, `glVertexAttrib2sv`, `glVertexAttrib3d`, `glVertexAttrib3dv`, `glVertexAttrib3f`, `glVertexAttrib3fv`, `glVertexAttrib3s`, `glVertexAttrib3sv`, `glVertexAttrib4Nbv`, `glVertexAttrib4Niv`, `glVertexAttrib4Nsv`, `glVertexAttrib4Nub`, `glVertexAttrib4Nubv`, `glVertexAttrib4Nuiv`, `glVertexAttrib4Nusv`, `glVertexAttrib4bv`, `glVertexAttrib4d`, `glVertexAttrib4dv`, `glVertexAttrib4f`, `glVertexAttrib4fv`, `glVertexAttrib4iv`, `glVertexAttrib4s`, `glVertexAttrib4sv`, `glVertexAttrib4ubv`, `glVertexAttrib4uiv`, `glVertexAttrib4usv`, `glVertexAttribPointer`, `glVertexPointer`. See the [core API index](api-reference.md).

<a id="op-primitive-assembly"></a>
## Primitive assembly
**Operation ID:** `primitive-assembly` · **Units:** VDM → TA → ISP

The semantic packet models already projected positions and bounded index storage. It validates a declared primitive envelope; it is not a native topology opcode. Assembly must account for topology, restart, bias, active attributes and incomplete primitives independently.

**Published source:** [vitrail-3D/beta-core/include/remesa/draw_packet.h · remesa_draw_packet](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/include/remesa/draw_packet.h).

**Worked example:** Eight indices in an independent triangle-list API input cover two complete triples and a two-index remainder. A strict host packet may refuse the remainder; the frontend must preserve API no-trailing-primitive semantics.

**Verification strategy:** Exercise counts 0, 1, 2, 3 and 8 and compare the exact complete primitives; distinguish frontend normalization from native packet admission.

**Evidence scope:** General architecture; exact VDM fields partial.

**Related API entries:** `glDrawArrays`, `glMultiDrawArrays`. See the [core API index](api-reference.md).

<a id="op-viewport"></a>
## Viewport and coordinate mapping
**Operation ID:** `viewport` · **Units:** USSE → TA → ISP

Transform clip coordinates by division through w, then map normalized coordinates with viewport origin and half-width/height scaling. Depth uses near/far range separately. Do not shrink a viewport to simulate scissor.

**Architecture reference:** [draw.md](draw.md).

**Worked example:** For viewport (8,4,64,32), NDC (-0.5,0.5) maps to (24,28). With depth-range [0.2,0.8], NDC z=0 maps to 0.5.

**Verification strategy:** Render with unequal viewport dimensions and nonzero origin, compare exact interior placement and target exterior. Reverse capture orientation only in the image comparison.

**Evidence scope:** Physical scoped viewport; R131 negative.

**Related API entries:** `glViewport`. See the [core API index](api-reference.md).

<a id="op-clipping"></a>
## Homogeneous clipping
**Operation ID:** `clipping` · **Units:** USSE → TA → ISP

Perform homogeneous clipping against the API clip inequalities before dividing by w. An edge crossing a clipping plane generates a vertex by interpolation in clip-space, together with the affected attributes. Exact native USSE/MTE clipping fields remain outside the published grammar.

**Architecture reference:** [polygon-walkthrough.md](polygon-walkthrough.md).

**Worked example:** At right plane x=w=1, edge A=(0,0,0,1), B=(2,1,0,1) intersects at t=0.5, position (1,0.5,0,1); attribute values 0 and 1 interpolate to 0.5.

**Verification strategy:** Use one fully outside primitive and one crossing x=w, compare expected clipped silhouette and interpolated color; distinguish incorrect perspective division from edge quantization.

**Evidence scope:** Bounded experimental paths.

**Related API entries:** `glClipPlane`. See the [core API index](api-reference.md).

<a id="op-culling"></a>
## Face culling
**Operation ID:** `culling` · **Units:** TA → ISP

The signed projected area and configured front-face orientation classify a nondegenerate triangle. Culling is distinct from clipping: an inside-facing triangle can be discarded without moving its vertices. A coordinate-system reflection changes the sign of winding.

**Architecture reference:** [isp-pbe.md](isp-pbe.md).

**Worked example:** A=(0,0), B=(4,0), C=(0,4) has signed double area +16; swapping B/C gives -16.

**Verification strategy:** Draw both orientations with FRONT, BACK and disabled culling. Check that orientation changes only the selected triangle and depth remains unchanged where culled.

**Evidence scope:** Selected physical fixtures; full conformance pending.

**Related API entries:** `glCullFace`, `glFrontFace`. See the [core API index](api-reference.md).

<a id="op-scissor"></a>
## Scissor and empty rectangles
**Operation ID:** `scissor` · **Units:** API → ISP → 2D → PBE

The helper clips half-open unsigned rectangles to the framebuffer and classifies invalid, empty, partial or full coverage. Vitrail's historical scratch-resolve route preserves original viewport and limits the returned copy region, rather than claiming arbitrary ISP scissor encoding.

**Published source:** [vitrail-3D/beta-core/vitrail_gl_framebuffer_rect.h · vitrail_gl_framebuffer_rect](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_gl_framebuffer_rect.h).

**Worked example:** 64×64 with rectangle [10,45) × [12,49) contains 35×37 = 1,295 pixels; 2,801 other target pixels must remain intact.

**Verification strategy:** Test empty and fully outside rectangles, clipping beyond the right edge and partial writes with distinct exterior/depth sentinels. Historical 589,824 comparison is scoped, not all scissor states.

**Evidence scope:** R132/R133 physical, 589824 pixels in R133, not zero-copy.

**Related API entries:** `glScissor`. See the [core API index](api-reference.md).

<a id="op-subpixel"></a>
## Subpixel raster precision
**Operation ID:** `subpixel` · **Units:** TA → ISP

Subpixel precision concerns quantization of geometric edges relative to pixel sample centers. The actual hardware coordinate representation and edge rule must be calibrated independently of numerical API state such as GL_SUBPIXEL_BITS.

**Architecture reference:** [isp-pbe.md](isp-pbe.md).

**Worked example:** A 1/16-pixel displacement moves a coordinate by 0.0625. Translation from x=10.4375 to x=10.5 crosses a nominal center at 10.5; inclusion still depends on the oriented shared-edge rule.

**Verification strategy:** Historical R142 compared 64 physical triangles and 262,144 pixels exactly. Extend with shared edges at several slopes and fractional positions; do not infer a bitfield from the result.

**Evidence scope:** R142 64 triangles, 262144 comparisons exact.

<a id="op-interpolation"></a>
## Perspective-correct interpolation
**Operation ID:** `interpolation` · **Units:** USSE → PDS → TA → ISP

Screen-space barycentric weights follow signed opposite-edge areas. Perspective interpolation divides weighted a/w by weighted 1/w; fragment inputs must match linked stage positions/component roles. Flat values follow separate provoking rules.

**Architecture reference:** [polygon-walkthrough.md](polygon-walkthrough.md).

**Worked example:** For equal screen weights (1/3,1/3,1/3), attributes (0,0,1), w=(1,1,2), the perspective-correct attribute is (1/6)/(5/6)=0.2, not 1/3.

**Verification strategy:** Use vertices with different w and nonconstant attributes. Compare selected interior samples against the calculated value, then preserve exterior and compare linked two-varying cases.

**Evidence scope:** R136 two groups physical; full varying combinations pending.

<a id="op-flat-color"></a>
## Flat and smooth color
**Operation ID:** `flat-color` · **Units:** USSE → PDS → ISP

The public classifier identifies a bounded flat-color fragment-input semantic pattern; it is not a hardware flat-shading opcode. A constant fragment shader, a linked flat varying and a smooth varying coinciding numerically are distinct shader contracts.

**Published source:** [vitrail-3D/vitrail_shader_ir.h · remesa_shader_ir_fragment_flat_color_input](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_shader_ir.h).

**Worked example:** A triangle with vertex colors red, green, blue has ideal equal-w centroid RGB (1/3,1/3,1/3); flat provoking red instead yields (1,0,0).

**Verification strategy:** Use different colors per vertex and examine interior, not only vertices or clear pixels. Changing provoking rule must not alter geometry or target layout.

**Evidence scope:** Bounded color physical fixtures.

<a id="op-depth"></a>
## Depth test and writes
**Operation ID:** `depth` · **Units:** ISP → PBE → MMU

A fragment compares incoming window-depth against stored depth when enabled; writes are separately masked. Clear and render operations require the packed aspect layout and correct preservation of unused or stencil bytes.

**Architecture reference:** [isp-pbe.md](isp-pbe.md).

**Worked example:** With stored depth 0.7 and incoming 0.4, LESS passes; with depth writes disabled the stored value remains 0.7, not 0.4.

**Verification strategy:** Use overlap with red/green depths in both orders and test LESS, GREATER and disabled writes. Read back depth as well as color; observe R123 bounded aspect evidence only.

**Evidence scope:** R119/R120/R123 bounded; R143 preservation.

**Related API entries:** `glDepthFunc`, `glDepthMask`. See the [core API index](api-reference.md).

<a id="op-depth-range"></a>
## Depth range and polygon offset
**Operation ID:** `depth-range` · **Units:** TA → ISP → PBE

Map NDC z to the configured window-depth interval; polygon offset adds a slope-dependent term plus a representable-depth term under applicable state. Exact device bias representation and arithmetic require native validation.

**Architecture reference:** [draw.md](draw.md).

**Worked example:** For range [0.25,0.75] and NDC z=-0.5, zwin=0.25+(0.5/2)×0.5=0.375. Historical R43 reported a scoped 4,096-unit Z24 decrement per affected pixel.

**Verification strategy:** Hold geometry and depth function constant, vary range and bias independently; compare exact recorded depth for scoped positive and negative offsets.

**Evidence scope:** Selected R43 physical offset fixture.

**Related API entries:** `glDepthRange`, `glDepthRangef`, `glPolygonOffset`. See the [core API index](api-reference.md).

<a id="op-stencil"></a>
## Stencil compare, mask and operations
**Operation ID:** `stencil` · **Units:** ISP → PBE

Stencil compare uses reference and compare mask; choose the fail/depth-fail/pass update, then apply write mask. Packed depth/stencil resources must preserve the nonwritten aspect.

**Architecture reference:** [isp-pbe.md](isp-pbe.md).

**Worked example:** Old stencil 0xA5, replacement 0x3C, write mask 0x0F gives 0xAC. A compare mask 0xF0 and reference 0xA0 would pass EQUAL on the old value.

**Verification strategy:** Use front/back winding and distinct fail/depth-fail/pass cases; check all packed words and depth preservation, not only final visible color.

**Evidence scope:** Bounded packed depth/stencil routes.

**Related API entries:** `glStencilFunc`, `glStencilFuncSeparate`, `glStencilMask`, `glStencilMaskSeparate`, `glStencilOp`, `glStencilOpSeparate`. See the [core API index](api-reference.md).

<a id="op-blending"></a>
## Color and alpha blending
**Operation ID:** `blending` · **Units:** ISP → USSE → PBE

Blend consumes prior destination color, source output, factors and RGB/alpha equations. Attachment color format, alpha and ordering are part of admission; transparent operations cannot simply be reordered as opaque HSR.

**Architecture reference:** [isp-pbe.md](isp-pbe.md).

**Worked example:** Source red α=0.25 over blue with SRC_ALPHA/ONE_MINUS_SRC_ALPHA yields (0.25,0,0.75), near (64,0,191) for ideal RGBA8 RGB.

**Verification strategy:** Test noncommutative draw order and distinct alpha factors, using nonopaque destination and separate color masks. R44 lightmap/additive examples are specific scopes.

**Evidence scope:** R44 and R136 scoped physical; not every equation.

**Related API entries:** `glBlendColor`, `glBlendEquation`, `glBlendEquationSeparate`, `glBlendFunc`, `glBlendFuncSeparate`. See the [core API index](api-reference.md).

<a id="op-color-mask"></a>
## Per-channel color writes
**Operation ID:** `color-mask` · **Units:** ISP → PBE

Color mask controls which components an operation may update. A mask over logical RGBA is not a native byte mask until target format and component layout are established.

**Architecture reference:** [isp-pbe.md](isp-pbe.md).

**Worked example:** Old RGBA (10,20,30,40), new (200,150,100,50), red+alpha enabled yields (200,20,30,50). BGRA stores blue, green, red and alpha bytes in that order.

**Verification strategy:** Run clear and shader draw with single-channel and mixed masks over nonuniform initial pixels. Verify preserved masked channels and exterior independently.

**Evidence scope:** Limited physical clear/mask fixtures.

**Related API entries:** `glColorMask`. See the [core API index](api-reference.md).

<a id="op-alpha-test"></a>
## Discard and alpha test
**Operation ID:** `alpha-test` · **Units:** USSE → ISP

Legacy alpha comparison and shader discard are distinct frontend semantics; both can suppress fragment output. A cutout cannot be treated as unconditionally depth-writing opaque geometry before the shader determines discard.

**Architecture reference:** [usse.md](usse.md).

**Worked example:** For threshold 0.5, incoming alpha 0.2 is rejected under GREATER while 0.8 passes. The rejected fragment must not overwrite previous color or depth.

**Verification strategy:** Use a two-color texture with alpha below/above threshold, render overlapping geometry and compare both color and stored depth; preserve blending state to isolate discard.

**Evidence scope:** Selected physical alpha-test cases.

**Related API entries:** `glAlphaFunc`. See the [core API index](api-reference.md).

<a id="op-multisample"></a>
## MSAA and coverage masks
**Operation ID:** `multisample` · **Units:** ISP → PBE

A multisampled attachment has per-sample coverage and potentially per-sample depth/stencil state. Resolve semantics and sample positions must be validated independent of the ordinary single-sample draw. The public path does not establish native MSAA.

**Architecture reference:** [isp-pbe.md](isp-pbe.md).

**Worked example:** An illustrative 4-sample edge covers two samples with opaque red over black; a simple equal-weight resolve yields half red. That is an oracle example, not SGX sample placement.

**Verification strategy:** Qualify actual supported sample counts, edge sample coverage, masked updates and resolve destination. Reject unsupported counts instead of advertising them.

**Evidence scope:** Unqualified.

**Related API entries:** `glSampleCoverage`. See the [core API index](api-reference.md).

<a id="op-queries"></a>
## Occlusion and timing queries
**Operation ID:** `queries` · **Units:** ISP → DRM

Occlusion or timing queries associate an interval with the correct context and execution generation. Availability and result retrieval must not expose stale data from a prior query; raw IRQ/events do not substitute for a query counter.

**Architecture reference:** [kernel-execution.md](kernel-execution.md).

**Worked example:** Two sequential query objects Q7 and Q8 can complete independently; a result identified as Q7 must never mark Q8 available. An empty occlusion interval expects zero in an API-semantic example.

**Verification strategy:** Compare a fully occluded primitive, a visible one and an empty interval, then test interleaved clients and delayed result availability. No hardware query encoding is published.

**Evidence scope:** Unqualified.

**Related API entries:** `glBeginQuery`, `glDeleteQueries`, `glEndQuery`, `glGenQueries`, `glGetQueryObjectiv`, `glGetQueryObjectuiv`, `glGetQueryiv`, `glIsQuery`. See the [core API index](api-reference.md).

<a id="op-render-pass"></a>
## Render target lifecycle
**Operation ID:** `render-pass` · **Units:** TA → ISP → PBE → MMU

The checked render-pass model associates a writer ticket and content generation with load/preserve/discard and store outcomes. A pending writer forbids CPU overwrite; finish requires the matching receipt, not merely an elapsed timeout.

**Published source:** [vitrail-3D/beta-core/vitrail_render_pass.h · remesa_render_pass_finish](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_render_pass.h).

**Worked example:** A texture target initialized at generation 5 becomes a candidate writer for serial 9; a receipt for serial 8 cannot publish its new content. Exact model state changes depend on validated ticket.

**Verification strategy:** Run test_render_pass.c including rejected stale receipt, paired finish, cancellation and failure. Physical render-pass qualification still requires actual consumer generation.

**Evidence scope:** Bounded typed scene contracts physical.

<a id="op-clear"></a>
## Color, depth and stencil clear
**Operation ID:** `clear` · **Units:** 2D → ISP → PBE

The clear lease/plan validates the target, dimensions/pitch and the operation receipt independently of a regular shader draw. Clearing alpha-bearing BGRA cannot be treated as opaque BGRX; depth/stencil masks and scissor remain separate.

**Published source:** [vitrail-3D/beta-core/vitrail_color_clear_contract.h · vitrail_clear_color_plan](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_color_clear_contract.h).

**Worked example:** For 64×64 tightly packed BGRA8, 4,096 pixels occupy 16,384 bytes; clear (R,G,B,A)=(255,0,64,128) gives bytes 40 00 FF 80 in hex per pixel.

**Verification strategy:** Compare BGRA channels including alpha, unchanged depth and masked/clipped regions; R143 physical color clear identifies the bounded route, not all clears.

**Evidence scope:** R143 native BGRA color clear, not general masks.

**Related API entries:** `glClear`, `glClearAccum`, `glClearColor`, `glClearDepth`, `glClearDepthf`, `glClearIndex`, `glClearStencil`. See the [core API index](api-reference.md).

<a id="op-framebuffer"></a>
## FBO, textures and renderbuffers
**Operation ID:** `framebuffer` · **Units:** API → MMU → PBE

Framebuffer completeness and target admission require matching dimensions, format, layouts and retained references. Renderbuffer attachment, texture attachment and Xorg pbuffer have different ownership and presentation semantics.

**Published source:** [vitrail-3D/beta-core/vitrail_render_pass.h · remesa_render_pass_admit](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_render_pass.h).

**Worked example:** Color 64×64 RGBA8 and depth 64×64 Z24S8 each need 16,384 logical bytes. Replacing depth with 32×32 cannot silently reuse the same paired-scene plan.

**Verification strategy:** Test incomplete attachment combinations before issue, then qualified render targets and exact readback/presentation. Keep pbuffer export distinct from FBO rendering.

**Evidence scope:** Physical bounded FBO and pbuffer paths.

**Related API entries:** `glBindFramebuffer`, `glBindRenderbuffer`, `glCheckFramebufferStatus`, `glDeleteFramebuffers`, `glDeleteRenderbuffers`, `glFramebufferRenderbuffer`, `glFramebufferTexture2D`, `glGenFramebuffers`, `glGenRenderbuffers`, `glIsFramebuffer`, `glIsRenderbuffer`, `glRenderbufferStorage`. See the [core API index](api-reference.md).

<a id="op-readpixels"></a>
## Readback and pack layout
**Operation ID:** `readpixels` · **Units:** PBE → 2D → MMU

Readback requires retired visible data and correct source pitch, offset, format and pack orientation. The DMA-BUF snapshot helper is a software snapshot route, not proof of the native render itself.

**Published source:** [vitrail-3D/vitrail_dmabuf_snapshot.h · remesa_dmabuf_read](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_dmabuf_snapshot.h).

**Worked example:** For conventional default pack alignment 4 and RGB bytes for width 5, logical row is 15 bytes, packed row stride 16; two rows reach 31 exclusive bytes if no trailing padding is written.

**Verification strategy:** Use odd-width rows and distinct per-row/channel data; verify exact returned bytes, pack padding and error on unsupported layout. Historical official read_pixels case passed a scoped physical route.

**Evidence scope:** R143 official prerequisite read_pixels pass.

**Related API entries:** `glGetTexImage`, `glReadPixels`. See the [core API index](api-reference.md).

<a id="op-flush"></a>
## Flush and finish
**Operation ID:** `flush` · **Units:** API → DRM → FENCE

Flush schedules pending work as required by the API, while finish establishes completion of relevant earlier operations. The public lifetime model requires explicit matching retirement and separate publish; a flush-success status is not a final fence.

**Published source:** [vitrail-3D/beta-core/include/remesa/resource.h · remesa_resource_retire](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/include/remesa/resource.h).

**Worked example:** If operation 11 is pending and a later API flush returns, resource unmap must still be refused until the authenticated completion for 11 and relevant consumers retire.

**Verification strategy:** Run the public driver-lab ordering cases, then a physical flush/finish sequence followed by dependent readback; reject delayed or mismatched receipts.

**Evidence scope:** Bounded retirement proofs.

**Related API entries:** `glFinish`, `glFlush`. See the [core API index](api-reference.md).
