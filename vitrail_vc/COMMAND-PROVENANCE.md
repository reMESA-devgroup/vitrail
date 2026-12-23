# MSVDX command generation: source provenance addendum

I used **both** the public MIT-licensed PSB/MRST code and observations from my analysis of the historical `psb_drv_video.so` during development. I'm not claiming this is a clean-room implementation or that I worked exclusively from the public sources. I'm not including the proprietary binary or its disassembly in this repository. These files are my experimental Render Recycle implementation, not the binary's original source. I still don't have a complete origin record for every constant or function.

## Public reference checked

I checked the following files from the public Android source revision `b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489` of Intel/Imagination `psb_video`:

- [src/mrst/psb_H264.c](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/mrst/psb_H264.c) (SHA-256 of decoded source `d6936b9d77d427eb4c62297fe923f72da8bac16c8450fccf869a17f1f95c047f`).
- [src/psb_cmdbuf.c](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/psb_cmdbuf.c) (SHA-256 `7c590bf05f2e762e0f369b664355573edc1a2e337c76ea411341dc89fd97e9cd`).
- [src/psb_cmdbuf.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/psb_cmdbuf.h).

I've retained the Intel/Imagination copyright, license and author notice in the two published command C files. In particular, the 22 VLC register-table data values in `remesa_vaapi_msvdx_state.c` match the public PSB H.264 array exactly, in the same order. SHA-256 of the 22 little-endian uint32 values: `7faab15d9a35fe78f7f658799b9f8d072a9d033984dccba94bee4af2343a253e`. This is independent of the previously documented 520-word VLC codebook. The public command buffer source also demonstrates the SR_SETUP/BITSTREAM_DMA pair and conditional-skip, RENDEC and register-pair operations. These are observed source correspondences, not proof that every bit-field and command layout on MRST transfers to Poulsbo.

## Cross-check with historical drivers

I compiled my VLC register encoder and codebook copier from commit `6dd696275d49c073970f736d9488fde661bd48ec`. The actual 176 bytes of register/value pairs (excluding the command header) and 1,040 bytes of codebook data matched both the Dell `psb_drv_video.so` and the Cisco Cius `pvr_drv_video.so` exactly. I then independently reconstructed the same 1,216 bytes from the public MIT table and headers. The combined SHA-256 is `897054ff3dafb268cc0ea5384e7243cfd2408c6d0da11af9d0dc25a8e92652b0`.

I also matched 12 register offsets using the public hardware headers. The public [`REGISTER_OFFSET` macro](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_offsets.h) adds the address tag `0x04800000`; the [register block offsets](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_defs.h) and [VLC register offset](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_vec_reg_io2.h) account for the full tagged address sequence. See my [MSVDX provenance](../MSVDX-PROVENANCE.md#comparing-the-old-drivers-with-my-implementation) for the exact offsets, binary identities and source links.

I ran my host tests, not the old binaries. This pins down the public source correspondence for the VLC data and those offsets, not every hardware command format or the full driver.

## Review status by component

| Files / feature | Evidence | Remaining to verify |
| --- | --- | --- |
| `remesa_vaapi_msvdx_packet.c/.h` | Source references above; public command-buffer semantic correspondence; local serialization and bounds checks | Exact Poulsbo render-message ID/layout, LLDMA word fields, preload length/address, relocation offsets and source-level attribution for each hardware constant |
| `remesa_vaapi_msvdx_state.c/.h` | Public FE/BE functions, exact 22 pairs and 520 VLC words; register offsets and tag checked against public headers; Intel/Imagination notice retained | Remaining FE/BE bit-field equivalence, RENDEC length/ordering, surface stride and output/reference state templates |
| `remesa_vaapi_surfaces.h` | Existing userspace surface API declarations needed by state module, not an implementation | Full GEM ownership, DMA lifetime, synchronization and kernel side are outside this slice |
| `reference/remesa_vaapi_msvdx_vlc.c` | Exact public 520-word table, original notice | Not firmware; hardware consumption is separate |
| Historical `psb_drv_video.so` | I used this binary as a second reference; the VLC data also matches the public source. [MSVDX-PROVENANCE.md](../MSVDX-PROVENANCE.md) identifies the binary and its SHA-256. | Map which details were inferred from the binary versus public register documentation, and establish acceptable source provenance with reviewers |

The original snapshot SHA-256 is `b2eb06b5fee7829455c5468930d2b84848f6f237a78c71d81ba0565f815937bf`. I added only notices and references to the two original C files; the command logic and header declarations are unchanged. I'm sharing these sources for review, not claiming they're upstream-ready. I'm not distributing the proprietary binary or material from SGX535 3D. I'm not claiming new hardware qualification or legal clearance.

The command test `sh tests/check-commands.sh` builds the original functions (plus their preserved source notices), checks VLC table structure, render message serialization, typed relocation placeholders and negative cases on host. I ran it again, and both the command test and the original host lifecycle test passed. I didn't run hardware or firmware in this comparison.
