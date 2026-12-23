# MSVDX command generation: source provenance addendum

The authorship context reported by the maintainer is **both** the public MIT-licensed PSB/MRST code and historical `psb_drv_video.so` reverse-engineering/reference observations. Do not describe this as a clean-room implementation, or as solely derived from the public sources. The proprietary binary and its disassembly are not included in this repository. The source files below are the experimental Render Recycle implementation, not the binary's original source. No claim is made that every constant or function has a complete origin record.

## Public reference checked

The files are from the immutable public Android source revision `b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489` of Intel/Imagination `psb_video`:

- [src/mrst/psb_H264.c](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/mrst/psb_H264.c) (SHA-256 of decoded source `d6936b9d77d427eb4c62297fe923f72da8bac16c8450fccf869a17f1f95c047f`).
- [src/psb_cmdbuf.c](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/psb_cmdbuf.c) (SHA-256 `7c590bf05f2e762e0f369b664355573edc1a2e337c76ea411341dc89fd97e9cd`).
- [src/psb_cmdbuf.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/psb_cmdbuf.h).

The full Intel/Imagination copyright, license and author notice is retained in the two published command C files. In particular, the 22 VLC register-table data values in `remesa_vaapi_msvdx_state.c` match the public PSB H.264 array exactly, in the same order. SHA-256 of the 22 little-endian uint32 values: `7faab15d9a35fe78f7f658799b9f8d072a9d033984dccba94bee4af2343a253e`. This is independent of the previously documented 520-word VLC codebook. The public command buffer source also demonstrates the SR_SETUP/BITSTREAM_DMA pair and conditional-skip, RENDEC and register-pair operations. These are observed source correspondences, not proof that every bit-field and command layout on MRST transfers to Poulsbo.

## Review status by component

| Files / feature | Evidence | Remaining to verify |
| --- | --- | --- |
| `remesa_vaapi_msvdx_packet.c/.h` | Source references above; public command-buffer semantic correspondence; local serialization and bounds checks | Exact Poulsbo render-message ID/layout, LLDMA word fields, preload length/address, relocation offsets and source-level attribution for each hardware constant |
| `remesa_vaapi_msvdx_state.c/.h` | Public FE/BE functions and exact 22-word data match; original Intel/Imagination notice added | Remaining FE/BE bit-field equivalence, tagged register encoding, RENDEC length/ordering, surface stride and output/reference state templates |
| `remesa_vaapi_surfaces.h` | Existing userspace surface API declarations needed by state module, not an implementation | Full GEM ownership, DMA lifetime, synchronization and kernel side are outside this slice |
| `reference/remesa_vaapi_msvdx_vlc.c` | Exact public 520-word table, original notice | Not firmware; hardware consumption is separate |
| Historical `psb_drv_video.so` | Maintainer reports analysis as a second reference. [MSVDX-PROVENANCE.md](../MSVDX-PROVENANCE.md) identifies the binary and its SHA-256. | Map which details were inferred from the binary versus public register documentation, and establish acceptable source provenance with reviewers |

The original snapshot SHA-256 is `b2eb06b5fee7829455c5468930d2b84848f6f237a78c71d81ba0565f815937bf`. Only notices and references were added to the two original C files; the command logic and header declarations are unchanged. These sources are made available for review, not represented as upstream-ready. Neither the proprietary binary nor material from SGX535 3D is distributed. No new hardware qualification or claim of legal clearance is implied.

The command test `sh tests/check-commands.sh` builds the original functions (plus their preserved source notices), checks VLC table structure, render message serialization, typed relocation placeholders and negative cases on host. It passed for this publication; the original host lifecycle test passed again. No hardware or firmware runs were performed.
