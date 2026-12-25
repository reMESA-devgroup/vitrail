# Memory formats, addressing and data residency

A device driver has several address spaces: client object names, per-file DRM handles, CPU virtual mappings, backing pages, DMA addresses, GPU virtual addresses, and offsets within buffers. They are not aliases by default. The validated kernel owns address translation and pins backing for the duration of potential hardware use.

## Linear surfaces

For an uncompressed, single-plane linear surface, a byte interval covering a rectangle requires checked arithmetic: if width and height are nonzero, the last exclusive byte is offset + (height−1) × pitch + width × bytes_per_pixel; the result must fit the backing allocation. Pitch must cover the logical row bytes and satisfy the chosen format and hardware alignment. This formula does not apply directly to tiled, compressed or multi-plane formats.

| Example | Layout at minimum tightly packed pitch | Example 1280 × 800 footprint |
| --- | --- | --- |
| RGBA8 / BGRA8 | 4 bytes per pixel | 4,096,000 B (3.90625 MiB) |
| RGB565 | 2 bytes per pixel | 2,048,000 B |
| Z24X8 / Z24S8 | 4 bytes per pixel, preserve packed channels | 4,096,000 B |
| R8 | 1 byte per pixel | 1,024,000 B |

A 1280×800 color and depth pair already nominally consumes 7.8125 MiB before padding, additional back buffers, scratch, tile storage or command/shader allocations. On an Atom with shared 1 GB RAM, address validity alone is not an adequate memory-pressure policy.

The four-byte components of BGRA8 in CPU-visible byte order are B, G, R, A; the shader's logical RGBA and packed little-endian integer representation are different descriptions. Verify format vs pixel order independently; an opaque clear can conceal a broken alpha channel.

## Tiled, compressed and video surfaces

- Tiling/twiddling maps logical texel coordinates to physical offsets. A correct renderer must share the same layout with texture sampling, copies and the buffer consumer. Avoid assuming that linear byte offsets describe a tiled texture, and never infer SGX modifier bits from a generic algorithm.
- Mip levels require independently validated extents, dimensions, offsets, alignment, completeness and a safe sampler descriptor. A base-level image appearing correct is not evidence of correct LOD.
- Block compression stores blocks instead of one value per pixel. PVRTC1 requires the format's minimum block footprint and valid complete-level payload. Public validation of sizes is not native SGX decompression.
- NV12 has a luma plane plus interleaved UV chroma. For even 720p dimensions, tightly packed 1280×720 Y = 921,600 bytes, UV = 460,800 bytes; 1,382,400 bytes total before pitch/plane padding. Each plane must be validated and the consumer must retain surfaces until release. Multiple buffers and decode references are necessary to pipeline video.

## Residency and ordering

Allocate → bind → pin/map → submit → native completion → retire → transfer/share → consumer release → reuse. A data dependency can add a fence before sampling a render target. A CPU mapping may require synchronization and cache visibility; releasing a mapping is not the same as freeing backing. R140 specifically released the verified idle cached CPU view while keeping backing, lease and ownership checks intact.

Use read-only telemetry for live resident bytes, allocations per role, BO map/pin counts, outstanding scenes and verified fences. General DPM free-page telemetry for the current driver remains unresolved. Do not inflate the experimental texture budget or assume that a resident allocation is idle when its current owner is unknown.

[Linux DRM GEM and memory management](https://docs.kernel.org/gpu/drm-mm.html) · [KMS framebuffer layout and plane lifecycle](https://docs.kernel.org/6.8/gpu/drm-kms.html) · [Vitrail resource UAPI](uapi.md).
