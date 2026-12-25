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
