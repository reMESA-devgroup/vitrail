# MSVDX: initial Mesa review slice

This is a **source review snapshot**, not an installable driver, a release, or a merge request. The point is to allow Mesa developers to review the video backend independently of SGX535 3D, without needing a proprietary userspace driver or the private test suite.

The code comes from the Render Recycle snapshot documented in [MSVDX-PROVENANCE.md](../MSVDX-PROVENANCE.md), based on Mesa 25.2.0. The input archive SHA-256 is `b2eb06b5fee7829455c5468930d2b84848f6f237a78c71d81ba0565f815937bf`. The files preserve their original paths relative to Mesa under `mesa/`, with their SPDX headers; only explanatory comments and third-party notices were added or edited for this publication. AI assistance is already disclosed in [PROVENANCE.md](../PROVENANCE.md). This is not a clean-room or complete provenance claim.

## Start here

| Code | What to review |
| --- | --- |
| [vitrail_video_codec.c](mesa/src/gallium/drivers/vitrail/vitrail_video_codec.c) | Gallium codec lifecycle, bitstream packing, explicitly synchronous submission |
| [vitrail_msvdx_picture.c](mesa/src/gallium/drivers/vitrail/vitrail_msvdx_picture.c) | Gallium H.264 picture to the transport descriptor; slice, reference and profile checks |
| [vitrail_msvdx.c](mesa/src/gallium/drivers/vitrail/vitrail_msvdx.c) | Capability admission and single-NAL packing |
| [vitrail_msvdx_fence.c](mesa/src/gallium/drivers/vitrail/vitrail_msvdx_fence.c) | sync_file completion status; readable fd is not proof of success |
| [transport/](mesa/src/gallium/drivers/vitrail/transport/) | H.264 descriptors, validation, owned snapshots, surface lifetime and explicit NV12 copy helper |
| [Command generation](mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_msvdx_packet.c) and [decoder state](mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_msvdx_state.c) | Host serialization, typed relocations, FE/BE state and VLC setup (review only) |
| [Experimental DRM wire ABI](mesa/src/gallium/include/remesa/) | MSVDX submit/query and file-owned video GEM allocation contracts |

The transport interface in the codec is deliberately shown as an interface: the full screen registration, job assembly/submission, kernel validator/queue, and display/Overlay2 paths are not part of this review. The two low-level command-generation modules and their headers are now included for source review. They are experimental: see [the command provenance addendum](COMMAND-PROVENANCE.md) for the verified public table and the outstanding Poulsbo-specific details. No firmware, OEM driver binaries, proprietary disassembly, private harness, full Mesa checkout or 3D implementation is included. The copy helper is explicitly a CPU copy, not evidence of zero-copy presentation.

The selected ABI is the **experimental Render Recycle** variant: ioctls 27/28/29, submit record 72 bytes, sync_file fd, qualified and test-only bits kept apart. It is not an upstream DRM ABI, nor the separate later VA27 runtime-capability variant. The kernel/userspace copies of both exported headers were checked byte for byte in the input archive. The codec restricts execution to progressive single-slice 8-bit H.264 Baseline/Constrained Baseline I/P; do not infer broader support from historical VA enums, maximum array sizes or the hardware.

## Provenance example

[reference/remesa_vaapi_msvdx_vlc.c](reference/remesa_vaapi_msvdx_vlc.c) is included unchanged for source review only. It retains Intel and Imagination copyright and MIT permission notices and names the [original public psb_video source](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/mrst/psb_H264.c). The 520 little-endian 16-bit codec-table words have SHA-256 `251e799f9256dac2055c05ed3e4025c4389feea4ccac1cda4224edfbc202a1b9`. This is a codebook, not a firmware blob. It is built by the isolated command test below, not by the initial lifecycle test. For standard H.264 scaling lists and public API structures, see H.264 and libva; for the public PSB surface pitch convention, see the sources in the provenance document. No claim is made that every function's authorship history is complete.

## Host review check

On Linux with a C compiler, libdrm and libva development headers:

```sh
sh tests/check-review.sh
sh tests/check-commands.sh
```

This compiles six source modules with strict warnings and checks ABI layouts, qualification admission, split Annex-B input, simulated sync-file status via an injected ioctl, NV12 geometry, surface lifetime and H.264 constraints. The second test checks host command generation, VLC setup, relocation placeholders and rejected inputs. Neither accesses a GPU, submits a job or asserts that the decoder is stable.

For this publication, the host test passed using the snapshot's development headers. The two Gallium source files also passed syntax checks using the actual snapshot Mesa headers (including generated format definitions). The full Mesa driver cannot be built from this intentionally incomplete review slice.

## Questions for reviewers

- Can the video-only Gallium integration be reviewed independently of 3D?
- Which additional source provenance or paired kernel/UAPI material is required before upstream review?
- Would a single-slice constrained-baseline implementation be an acceptable first scope, assuming physical results, kernel isolation, and audited command encoding can be reproduced?

There is no claim of full hardware conformance here. Please treat the test and the codebook provenance separately from physical decode and scanout qualification.
