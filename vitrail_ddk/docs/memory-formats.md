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

## Stride, endianness and independent aspect preservation

For a four-byte linear pixel, coordinate (x,y) relative to the origin maps to byte offset y × pitch + x × 4. If a 1280 × 800 image uses pitch 5,120, its last pixel starts at 4,095,996. A 64-byte padded pitch of 5,184 changes the address of every row after the first, so the byte-layout identity must survive BO export and import. Copying consecutive width × height × cpp bytes assumes tight packing and is wrong for padded rows.

A little-endian CPU storing a numeric word 0xAARRGGBB places BB, GG, RR, AA in memory. For alpha=0x80, red=0x33, green=0x22, blue=0x11, the corresponding bytes are 11 22 33 80. A shader may nevertheless refer to a logical color in RGBA order. Texture sampling, shader export, target store, native 2D and display must agree on the format, not simply the fact that the pixel occupies four bytes. Packed depth/stencil complicates the issue: a depth-only operation on Z24S8 must preserve the stencil byte, and stencil-only must preserve depth.

In the historical R120/R123 scoped masked-copy/depth-stencil tests, physical SGX/2D operations were compared against independent word values, including sentinel regions. For R123 three aspect combinations produced identical expected word values over 4,096 words per source/destination with no CPU copy. These are prior qualified scopes and are not evidence for every layout or format. A new format needs tests across partial rectangles, offsets, row padding, overlap and unaligned requests that must be refused. Texture views of aliases require special care: a clear or render writes the underlying allocation, and a cached translated image can become stale even if the source object name is unchanged.

## Mapping granularity, cache and retirement

The 4 KiB public SGX-side software page-table layout decomposes a 32-bit VA into ten directory bits, ten page table bits and twelve byte-offset bits. The [MMU host codec](kernel-execution.md) tests this exactly, including 4 MiB directory boundaries and the address-space end. However an arithmetic field model knows neither which PFN the kernel actually pinned, nor whether its DMA mapping is legal. Allocation, mapping, translation visibility and data visibility are separate steps.

On integrated Poulsbo, CPU and device use shared system memory. Shared memory reduces the need for a separate discrete VRAM copy but does not eliminate synchronization, coherency or the demand for DRAM bandwidth. Retain DMA mappings and reservations while any engine or display consumer may access the data. A completed GPU write can still be invisible to a stale CPU cache or unsynchronized foreign consumer. Track resource generations so that retiring an old job cannot release or publish a new allocation reused at the same numerical address.
