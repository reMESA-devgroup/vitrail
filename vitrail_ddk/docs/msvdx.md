# MSVDX: independent video reconstruction

MSVDX is the dedicated video decode block, separate from SGX535 3D execution. The host constructs typed messages, bitstream and surface descriptors; the original MTX firmware remains a black box in the independent reconstruction. The 3D DDK does not imply video decoder compatibility.

| Area | Publicly documented contract / evidence |
|---|---|
| H.264 transport | Historical licensed PSB video sources describe message envelopes, slice parameters and DMA-related structures. |
| Queue and responses | Independent R12 work models the documented 32-byte render message and completion/failure/panic responses. The paired hardware variant still needs qualification. |
| LLDMA | The public descriptor header establishes a 32-byte descriptor, not every field's producer semantics. Missing fields remain unimplemented rather than inferred from firmware. |
| RENDEC and VLC | Public reference register/table definitions are separately traced and tested. |
| Kernel integration | Independent R14 self-test ran on the real Atom kernel with no video-block access. Later transport/MMIO objects are not physical decode qualification. |
| Original firmware | Needed for the current legacy video path; a redistribution license is being sought. No firmware images, decompiled routines or derived implementation from firmware are distributed here. |
| Overlay2 | Historical legacy 720p30 decode/display results near 29.86 fps; independent full video decoding and safe surface retirement remain distinct tasks. |

```mermaid
flowchart LR
 API["VA-API"] --> PP["H.264 parameters"]
 PP --> BUF["Bitstream + surface descriptors"]
 BUF --> ABI["Typed MSVDX ABI"]
 ABI --> MTX["Firmware black box"]
 MTX --> NV12["Decoded NV12"]
 NV12 --> O["Overlay2"]
 O --> R["Fence / retirement"]
```

The independent approach uses public licensed material with exact source provenance. The historical implementation and tests do not retroactively constitute a complete clean-room process. Keep the tracks isolated. The public [MSVDX provenance page](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/MSVDX-PROVENANCE.md) is the project's reference; do not treat it as a license to copy proprietary firmware.

## Decode is a stateful pipeline, not a 3D draw

The high-level API supplies picture parameters, reference information, slices and compressed bitstream data. H.264 decoding is a stateful process: a decoded reference surface may remain live across many later pictures even after the current frame has been displayed. Presentation order can differ from decode order; do not identify a decoded picture merely by the time at which it arrived from the accelerator. The decoded picture buffer, per-picture timestamp and fence, and actual display consumer ownership are independent lifetimes.

A typical pipeline first validates stream profile and picture dimensions, allocates a decoded output surface, checks all reference surfaces, and serializes the target-specific request. The device can access the compressed input, descriptor lists, entropy-decoding state and output surfaces through its own transport and memory contracts. The original MTX firmware transport must be treated as an independent target-specific ABI. Numeric message values verified for a later generation are not automatically valid on Poulsbo.

At 1280 × 720 with tightly packed NV12, the luma plane occupies 921,600 bytes and the interleaved chroma plane 460,800 bytes, total 1,382,400 bytes. Two such images already occupy 2,764,800 bytes (about 2.64 MiB), before padding and auxiliary storage. The UV plane's offset and row stride may differ from the tight example; import/export must carry actual layout metadata. Its chroma samples correspond to a 2 × 2 luma region; arbitrary odd-sized cropping needs a separately established chroma convention. Zero-copy transport means the decoder output allocation itself is retained for the display consumer without an intermediate pixel copy. It does not eliminate bitstream uploads, firmware control messages or synchronization.

## Error and recovery boundary

A picture can fail validation before issue, produce an error response, or leave execution progress uncertain. Keep those outcomes distinct. On uncertain issuance or a device error, preserve all referenced and output surfaces until qualified drain/reset establishes that hardware cannot access them. Do not let another client's picture reuse a slot based solely on software timeout. Audio/video synchronization must compare presentation times and real displayed frames, not the number of decoder messages.

The earlier legacy Mini 12 scope demonstrated approximately 29.86 FPS for a 720p30 path; that is a measured workload in one historical paired runtime. It is not the speed of the independent public reconstruction, a universal H.264 profile claim, or proof of browser playback integration. The reconstructed path may model and validate the public transport in host or kernel context without accessing the block. The [public video review tree](https://github.com/reMESA-devgroup/vitrail/tree/vitrail-ng/vitrail_vc) establishes the provenance boundary and known unresolved target-specific command semantics. No source is imported from restricted firmware.

## MTX programmability and the restricted CMC domain

MTX is a programmable embedded microprocessor in the video subsystem. The current firmware and host transport serve video decoding; general-purpose auxiliary execution is a proposed research direction, not a capability of this public driver. Host access, exclusive ownership, instruction semantics, DMA isolation and restoration of video service remain separately required. The separate chipset-management CMC domain is not part of PRISM-MTX or the video programming interface. Vitrail's policy categorically excludes CMC general-purpose programming. See [platform ownership boundaries](platform-poulsbo.md#chipset-management-and-video-microprocessor-are-different-domains).
