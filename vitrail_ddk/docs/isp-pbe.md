# Image synthesis and pixel backend: coverage, visibility and stores

**Hardware-centered engineering chapter:** Poulsbo / SGX535 rev121. The functional responsibilities described here follow the public PowerVR architecture and GLES API semantics. Bit encodings specific to SGX535 are deliberately not inferred. This is an engineering guide for a driver developer, not a complete vendor register programming manual.

## Sample coverage versus fragment values

The Image Synthesis Processor (ISP) consumes geometry relevant to a tile and participates in visibility determination and depth/stencil operations, as described in the [PowerVR per-tile rendering guide](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/per-tile-rasterization.html). The driver must present geometry and fixed-function state that achieve the target API result. A triangle's bounding rectangle is only an efficient search region; actual coverage is the intersection of the triangle, clipping, viewport, scissor, sample rules and relevant raster state. An all-filled rectangle cannot establish that a triangle was rasterized.

For three projected vertices A, B, C define the edge expression E(A,B,P) = (B.x-A.x)(P.y-A.y) - (B.y-A.y)(P.x-A.x). The signed double area E(A,B,C) determines projected orientation. A consistently oriented triangle normally has the same sign for all its interior edge expressions, subject to exact shared-edge ownership. Degenerate geometry has zero signed area, and edge cases require target API behavior. For two adjoining triangles forming a square, neither gaps nor double-coloring on the shared edge are acceptable when the spec assigns single coverage. Use a contrasting background and different source colors to expose either defect.

The coordinate quantization in the real hardware determines precision at the boundary. A geometric equation evaluated at high precision in a host reference is useful but not a guarantee of bit-exact SGX coverage for all configurations. The independent implementation must establish supported coordinate range, actual quantization, clipping, interpolation and point/line treatment before elevating API capabilities. A physical test of a single fractional alignment is not a complete subpixel conformance suite.

## Scissor and viewport are different restrictions

The viewport maps normalized coordinates into window coordinates. It changes where a transformed primitive lies, and may affect orientation and coverage. Scissor instead restricts permitted framebuffer writes after coordinate placement. A driver that emulates scissor by shrinking the viewport changes the position of the scene; a driver that clips a copy rectangle only after exposing partially written private output may corrupt unrelated pixels.

For example, a full 64 × 64 render target contains 4,096 pixels. A scissor rectangle starting at (10,12) with width 35 and height 37 contains 1,295 possible pixel positions. A clear obeying this scissor must update exactly those positions, subject to applicable masks, and preserve the other 2,801. A triangle inside this rectangle may cover fewer positions; do not use the full rectangle count as the triangle oracle.

Earlier Vitrail scissor qualification used a native full-frame copy to private scratch, native 3D rendering into that scratch and a clipped native 2D resolve. That path preserves the original viewport rather than pretending changing it is equivalent to scissor. It is a native assisted route with additional copy cost, not a claim that a specific SGX scissor register encoding has been independently established. Scope each result by the paired revision, color/depth state and exact compared region.

## Depth tests and writes

A normalized window-space depth value lies in the selected depth range; the API's depth comparison function decides whether the fragment may update the attachment according to the enabled state. The enabled depth comparison and depth write mask are independent. A draw can pass the comparison but leave previous depth unchanged if writes are masked. Conversely, the API's disabled depth test does not imply unconditional depth writes. Consult the [GLES2 specification](https://registry.khronos.org/OpenGL/specs/es/2.0/es_full_spec_2.0.pdf), chapter 4, for the API ordering and semantics.

For a nominal 24-bit unsigned normalized depth target there are 2^24 possible integer levels, 0 through 16,777,215. As a mathematical quantization reference, z=0.5 maps near 8,388,608 for nearest rounding. A physical oracle must account for the specification's permitted precision and the real qualified store representation; the expression does not assign a hardware conversion or compare instruction.

Use a deterministic depth sequence. Begin with a clear depth of 1, then draw a red opaque triangle at 0.6, followed by green at 0.2 under LESS with writes enabled. The overlap should show green and the depth corresponding to the nearer draw. If the second triangle is instead at 0.8, red remains in the overlap. Repeating the first scenario with depth writes disabled on the first draw produces a different depth state for the second; this exposes a backend that incorrectly couples test enable and write enable. Compare the whole packed target, not just the color outcome.

Depth formats such as Z24X8 and Z24S8 may both occupy four bytes per pixel. They are not semantically interchangeable. The X bits are not an active stencil attachment in one format; in the packed stencil format the stencil aspect has its own update rules. A depth-only operation must preserve stencil where that aspect exists. Stencil-only must preserve depth. The Vitrail R123 historical packed-aspect fixture physically verified three separate clear/copy combinations over 4,096 words, but that is a bounded validation and does not prove all native depth/stencil encodings.

## Stencil test, update and masks

The stencil test compares the masked stencil reference with the masked stored value, using the requested comparison function. The chosen stencil operation depends on which test outcome occurred (stencil failure, depth failure, or successful stencil/depth). The update is then constrained by the stencil write mask. Keep compare mask and write mask separate.

Consider an 8-bit stencil value S=0xa5, reference R=0x35 and comparison mask 0x0f. The masked values both equal 0x05, so EQUAL succeeds. Suppose the selected update for the applicable test outcome is REPLACE and write mask is 0x0f. The updated stencil is (S & ~0x0f) | (R & 0x0f) = 0xa5 in this deliberately matching-low-nibble example; changing the replacement value under a different test setup could update only the low nibble. A useful independent fixture varies the high and low parts of both the old and replacement value, and tests all three outcome paths. Merely drawing the same color cannot verify the packed stencil result.

Front/back stencil state may differ; winding and actual facing must be consistent with the primitive's assembly and viewport orientation. An admitted one-sided test does not establish two-sided stencil behavior, and the existence of an API enum does not supply the corresponding hardware selector.

## Fragment interpolation, shading and visibility

For a surviving sample, the interpolated input to a fragment shader derives from the linked vertex outputs. With perspective correction an input a is calculated conceptually as (Σλ_i a_i/w_i)/(Σλ_i/w_i), where λ_i are screen-space barycentric weights and w_i the vertex clip-space coordinates. This is distinct from a depth interpolation rule and from a constant uniform. For a vertex attribute used by both VS and FS, the driver must explicitly link its semantic and component at the stage boundary.

The public [PowerVR architecture guide](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/tile-based-deferred-rendering-index.html) describes opaque hidden-surface removal. However alpha discard, side effects and blending can impose later dependencies. It is not valid to discard an alpha-tested fragment's depth contribution before knowing whether the shader discards the fragment. Do not derive an SGX535 early-depth enable bit or scheduling sequence from the high-level architecture description. Qualify that mechanism independently.

## Color blending and masks

For ordinary additive blending with source factor F_s and destination factor F_d, the conceptual color equation is C_o = C_s×F_s + C_d×F_d per enabled component, followed by the applicable conversion to attachment representation. Separate RGB and alpha blend factors and equations are API state. Color write masks restrict which components are replaced.

For example, source color (1,0,0) with alpha 0.25 over a blue color (0,0,1), using SRC_ALPHA and ONE_MINUS_SRC_ALPHA for RGB, yields (0.25,0,0.75) before fixed-point conversion. On an ideal 8-bit normalized color target this is near (64,0,191). Reversing the draw order generally changes the result. Test nontrivial source/destination alpha separately because an opaque alpha=1.0 case can hide an erroneous alpha path.

The previous R44 physical scope checked multiplicative lightmap, additive ONE/ONE and separate alpha on a 496-pixel coverage fixture. It is evidence for those paired historical cases; complete core blending requires testing all relevant factors, equations, masks and target formats under actual pipeline conditions. For sRGB formats, the color-space conversion policy must be validated separately; no sRGB-capability claim follows from an ordinary normalized linear target.

## Pixel Back End (PBE) and memory writeback

The PBE stage is the endpoint that stores the rendering result in the memory representation consumed by another operation or display. The fragment output is in logical color components; target format and byte layout determine its final memory representation. For a BGRA8 image on the little-endian target, logical red can occupy byte 2, while alpha occupies byte 3. Output pitch and offset must derive from the actual mapped attachment, not a default width × four formula.

In a 64 × 64 BGRA8 reference with tightly packed rows the pitch is 256 bytes and total bytes are 16,384. With a 320-byte pitch, the final visible byte's exclusive end is 63×320+256=20,416. Padding at the end of every visible row is not logically part of a color rectangle. Whether an operation may touch padding is a documented implementation/format constraint and must be checked against the owned allocation and sentinel test. For tiled targets the linear formula is not a layout definition.

The independent PBE producer needs the target-specific binary grammar for format, store direction, footprint, any resolve and termination control. A software buffer layout descriptor is not that grammar. Do not publish a hardware format code unless there is a public authorized definition or a separately established experimental origin and evidence.

## Retire, verify, then present

The output attachment is not immediately readable by another engine or process just because an API draw returned. A native job may be queued, executed, retired, and made visible at distinct times. The backend must establish authenticated retirement, memory visibility, and permission for the receiving consumer before releasing references. A correctly filled color image can still be imported or displayed with wrong byte order, stride, modifier, orientation or stale synchronization.

Useful test sequence: clear color/depth/stencil with different sentinels; draw one known triangle; compare color/depth for interior and exterior; introduce overlap; test the depth outcomes and independent masks; add stencil; enable alpha blending with nontrivial input; finally qualify the sharing and displayed frame. Report negative cases as refused, failed before issue, or failed after issue as applicable. A native job that retires with incorrect pixels is still a rendering failure.

Continue with [Draw pipeline](draw.md), [native encoders](native-encoders.md), [memory formats](memory-formats.md), [kernel execution](kernel-execution.md), [presentation](presentation.md) and [conformance](conformance.md).
