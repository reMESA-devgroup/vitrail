# Inside the GPU: tile-based deferred rendering

The PowerVR family uses tile-based deferred rendering (TBDR). Public vendor descriptions establish the general stages, not the complete SGX535 binary ISA. Series6 USC instruction encodings must not be assumed compatible with Series5 USSE.

## Geometry and intermediate parameter memory

A draw supplies topology, layout, shaders, resources and render state. Indexed draws fetch indices; non-indexed draws use consecutive vertices. The vertex shader produces homogeneous XYZW and per-vertex attributes. Clipping can create additional vertices; division by W and viewport mapping yield screen coordinates. Culling and primitive assembly determine surviving geometry. Points and lines have different coverage rules from triangles; expansion into triangles is not native point/line proof.

In a Series5-oriented driver model, VDM is vertex-data/control stream, PDS dispatch supplies shader code/data and USSE executes shader work. The Tile Accelerator (TA) determines tile membership. Geometry and per-tile primitive lists occupy the parameter buffer (PB) in system memory. The DPM domain manages finite parameter storage; too many outstanding scenes require backpressure. Exact SGX535 field encodings and scheduling handshakes need revision-specific evidence.

```mermaid
flowchart TD
 A["Primitive + shader + state"] --> V["Vertex processing"]
 V --> C["Clip / project / cull"]
 C --> T["TA: tile membership"]
 T --> PB["Parameter buffer / tile lists"]
 PB --> ISP["ISP: coverage, visibility, depth/stencil"]
 ISP --> FS["Fragment shader and texture sampling"]
 FS --> B["Alpha / blend and color mask"]
 B --> W["Pixel back end: target store"]
 W --> MEM["Completed color / depth buffer"]
 MEM --> DC["Display or subsequent consumer"]
```

## Tile rendering

The renderer consumes geometry relevant to one tile. For opaque primitives, visibility can prevent shading hidden fragments. Discard, blend and side effects change ordering constraints, so early rejection is not unconditional. Fragment execution interpolates inputs, samples textures and computes output colors. The pixel backend stores attachments that survive the pass. Tile size, memory layout and exact register fields need confirmation on the target revision.

| Boundary | Driver contract |
| --- | --- |
| API → IR | Preserve GL semantics and link inputs/outputs |
| Compiler → dispatch | Native instruction selection, allocation, PDS linkage |
| Draw → scene | Topology, bounds, ordering, layout and lifetime |
| Kernel → hardware | Validate ownership, pin/map, submit only admitted command |
| Completion | Distinguish not-issued, issued, retired, failed/unknown |
| Display | Compatible export/import, synchronization and final consumption |

## Primary sources

[Imagination: TBDR](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/tile-based-deferred-rendering-index.html) · [Vertex processing](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/vertex-processing.html) · [Per-tile rasterization](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/per-tile-rasterization.html) · [Mesa Gallium context](https://docs.mesa3d.org/gallium/context.html).

Continue with [USSE](usse.md), [PDS](pds.md), [binary metadata](binary-reference.md) and [polygon flow](polygon-walkthrough.md).

## Silicon domains, data motion and rendering work

The distinction between tiler and renderer changes the way the software should retain resources. A vertex stream initially describes geometry; after transforming that geometry, the tiler needs space for its screen-space description and the references by which a renderer later retrieves it. An input buffer can be released only when the hardware no longer needs the input, not merely because a host function returned. Likewise a tile's temporary state is not an alternative to retaining the output buffer. The application may reuse a texture as a render target in another pass, so the driver must preserve both ordering and actual memory visibility between the accesses.

The parameter buffer is intermediate system-memory storage, not the final color image. A primitive that intersects multiple tiles may induce multiple tile references; a scene with a small framebuffer can still have substantial parameter-memory requirements. Conversely, an expensive shader can fill the fragment stage without generating a great deal of geometry. Track primitive count, attachment bytes, parameter storage and fragment workload separately to make sense of performance and out-of-memory behavior. No target-specific tile dimensions are assumed here.

For an illustrative tiling grid (not a target register definition), a framebuffer of width W and height H subdivided into tiles of dimensions Tw and Th has `ceil(W/Tw) × ceil(H/Th)` tile positions. With hypothetical 32 × 32 tiles, 1280 × 800 would be 40 × 25 = 1,000 tiles. A primitive whose bounding box covers the entire screen might have references in many of them; actual intersections require edge testing and hardware-specific list grammar. This illustrates why multiplying vertex count by an assumed fixed allocation cost is not an exact DPM budget.

## The opaque-versus-translucent distinction

Imagination's public architecture description explains that hidden opaque fragments need not be shaded, reducing fragment and memory work. The renderer must still satisfy the application's depth/stencil, coverage and color results. When a surface blends with previous content, the destination becomes an input to the blend equation. The implementation cannot freely reorder two translucent draws, since in general their composed colors differ with order. Fragment discard can also prevent treating a covered sample as opaque before fragment execution. These are architectural scheduling constraints, not sufficient evidence to set a particular SGX535 early-Z register bit.

A useful debugging sequence is to keep coverage, shader and targets simple while changing one relation at a time. First establish a fully covered opaque triangle over a known clear color. Add a second overlapping triangle at a different depth; then switch comparison mode; then enable depth writes independently of testing. Add blend only when the depth behavior already agrees with the reference. Each transition isolates a specific relationship and keeps exterior pixels available as sentinels. The public [ISP and pixel backend chapter](isp-pbe.md) spells out the expected per-sample semantics.

## Interfaces between blocks

A VDM description identifies geometry work; the PDS/USSE interface supplies the stage's required inputs and outputs. The TA supplies valid per-tile geometry references, while ISP determines sample visibility and the renderer runs fragment tasks and writes through the PBE. The driver must supply enough immutable and mapped state for every participating block while enforcing the output write windows. An MMU fault attributed to a requester can localize a first failure to the vicinity of that stage, but a later stage may merely be the first one to touch a previously malformed resource. Do not mistake the first fault location for the origin of corruption.

The hardware fields that connect these units are separate from GPL-licensed register offsets. See [native encoder engineering](native-encoders.md) for the verified boundaries. No numerical field is introduced here for tile size, parameter buffer page size, or native packet length solely from the functional diagram.
