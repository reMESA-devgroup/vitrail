# MSVDX, MTX and overlay

## Temporal ownership and video/display independence

Video decoding produces images with dependencies across pictures. A reference image can be required for a later prediction even after its display interval ends. A display consumer may hold a decoded image after the decoder no longer needs it. Consequently the allocator must track decoder reference ownership and display ownership separately. Two completion events can refer to the same allocation at different moments; the current generation must match before releasing any resource.

A hardware decoder also requires bitstream bounds, surface pitches/plane offsets, complete initialized descriptors and a target-specific control transport. Firmware response names alone do not establish a compatible message grammar. Confirm the exact historical public-source target before implementing any command, and keep the independent reconstruction separate from legacy physical evidence. See [MSVDX](msvdx.md) for an NV12 numerical example and [video flows](flows-video.md) for ownership transitions.

[Primary domain reference](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/MSVDX-PROVENANCE.md) · [Domain implementation background](msvdx.md) · [Evidence and source methodology](operation-methodology.md) · [Interactive hardware atlas](assets/hardware/index.html)

<a id="op-h264"></a>
## H.264 sequence/picture/slice parameters
**Operation ID:** `h264` · **Units:** MSVDX → MTX → DMA

Validate picture parameters and geometry, reference surfaces, IQ matrices and slice extents before converting to a target-specific decode message. H.264 parse-level validity is separate from original Poulsbo firmware ABI qualification.

**Published source:** [vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_h264.h · remesa_va_h264_validate_picture](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_h264.h).

**Worked example:** For 1280×720 progressive coded geometry, a 16×16 macroblock grid contains 80×45=3,600 macroblocks. Coded/display crop and reference dependencies remain separate.

**Verification strategy:** Test SPS/PPS changes, I/P/B picture references, invalid slice bounds and complete picture output hashes. Existing physical legacy decoding is not the independent public transport proof.

**Evidence scope:** Legacy physical H.264, independent R10–R16 not physical decode.

<a id="op-entropy"></a>
## CAVLC / CABAC and VLC tables
**Operation ID:** `entropy` · **Units:** MSVDX → MTX → DMA

Entropy decoding is distinct from inverse transform, prediction and decoded output. Public VLC-table copying can establish byte identity, but not hardware entropy state-machine compatibility for all streams.

**Published source:** [vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_msvdx_state.h · remesa_vaapi_msvdx_h264_vlc_table_copy](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_msvdx_state.h).

**Worked example:** The historical independently reproduced VLC table has 520 uint16 entries, exactly 1,040 bytes; its host hash does not prove CABAC execution.

**Verification strategy:** Compare table identity against recorded licensed source, then qualify CAVLC/CABAC streams and exact decoded NV12 independently; malformed streams must not overrun input.

**Evidence scope:** Legacy CABAC proof, independent public table validation.

<a id="op-references"></a>
## DPB, reference surfaces and reordering
**Operation ID:** `references` · **Units:** MSVDX → MMU → FENCE

The decoded-picture buffer retains reference surfaces across dependent pictures independently of display ownership. Recycle only when no decoder reference, display, export or unresolved writer remains.

**Published source:** [vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_contract.h · remesa_va_surface_reference_get](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_contract.h).

**Worked example:** If frame A is displayed and still referenced by picture B, releasing its display reference cannot recycle A. A separate decoder reference count must reach zero first.

**Verification strategy:** Run review lifetime tests for reference get/put, display/export retirement and recycle refusal; physically qualify reordered H.264 with reference-dependent output hashes.

**Evidence scope:** Legacy bounded decode; independent lifetime pending.

<a id="op-message"></a>
## MTX message ring & responses
**Operation ID:** `message` · **Units:** MTX → MSVDX → DMA → FENCE

A host envelope has message identity/size and referenced memory; acceptance of compiled software encoding does not establish the corresponding original MTX firmware's command ABI. Keep ring reservation, publish index and completion matching distinct.

**Published source:** [vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_msvdx_packet.h · remesa_vaapi_msvdx_render_message_encode](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_msvdx_packet.h).

**Worked example:** For an illustrative 128-byte ring and 32-byte message, three pending records occupy 96 bytes; exact wrap/padding and empty/full distinction belong to the verified firmware contract, not this arithmetic.

**Verification strategy:** Test complete-message reservation, malformed responses and failure/panic cases in the public transport, then qualify original Poulsbo firmware independently before issuing work.

**Evidence scope:** R12–R16 host/kernel transport; no independent hardware decode.

<a id="op-lldma"></a>
## LLDMA descriptors
**Operation ID:** `lldma` · **Units:** DMA → MSVDX → MTX → MMU

Descriptor encoding follows the public software model with validated roles. Descriptor size, direction, transfer-unit meaning, linked-list termination, pointer location and MMU context need target-specific evidence; a partial producer must remain scoped.

**Published source:** [vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_msvdx_packet.h · remesa_vaapi_msvdx_lldma_descriptor_encode](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_msvdx_packet.h).

**Worked example:** The reviewed historical public descriptor structure is 32 bytes. Four contiguous descriptors would occupy 128 bytes, not necessarily a legal original-Poulsbo chain.

**Verification strategy:** Check bounds and relocation role per descriptor, refuse unresolved transfer fields. Only exact live transfer content and verified final DMA quiescence qualify a physical chain.

**Evidence scope:** Independent public structure tests only.

<a id="op-rendec"></a>
## RENDEC and decode memory
**Operation ID:** `rendec` · **Units:** MSVDX → DMA → MMU

RENDEC state and intermediate decode resources must be bounded and retained while the device uses them. Public state serialization is profile-specific; its later-generation model is not automatically an original Poulsbo hardware sequence.

**Published source:** [vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_msvdx_state.h · remesa_vaapi_msvdx_h264_baseline_backend_encode](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_msvdx_state.h).

**Worked example:** If two separate state windows each occupy 4 KiB, their logical memory is 8 KiB; actual buffer sizes and hardware-address fields must follow the admitted target contract.

**Verification strategy:** Validate profile, ownership, state sizes and relocation; compare complete decoded output only after the exact target-generation sequence is independently established.

**Evidence scope:** Public references partial; no complete independent ABI.

<a id="op-nv12"></a>
## NV12 surfaces and planes
**Operation ID:** `nv12` · **Units:** MSVDX → MMU → DISPLAY

NV12 stores luma and interleaved chroma in two planes with subsampling. The layout planner validates sizes and strides; the output format description does not prove decode or scanout support.

**Published source:** [vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_contract.h · remesa_va_nv12_layout](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_contract.h).

**Worked example:** Tight 1280×720 Y=921,600 bytes, UV=460,800 bytes, total 1,382,400. Each actual plane may have larger pitch/alignment and differing offsets.

**Verification strategy:** Test odd-size rejection or defined handling, plane extent/offset, row padding and display chroma orientation. Compare actual decoder NV12 bytes and consumer output separately.

**Evidence scope:** Legacy physical zero-copy 720p30 path.

<a id="op-overlay"></a>
## Overlay2 and presentation timing
**Operation ID:** `overlay` · **Units:** DISPLAY → MSVDX → FENCE

Overlay2 is display presentation of a decoded surface using the chipset's display path. A surface may remain live for scanout after decoding retires; update latch, color conversion and release require a defined consumer contract.

**Architecture reference:** [msvdx.md](msvdx.md).

**Worked example:** At 30 FPS presentation period is 33.33 ms. The historical legacy 29.86 FPS result is measured in its scoped workload, not the independent path's performance.

**Verification strategy:** Track decoded frame identity/PTS, output luma/chroma, actual overlay latch and old surface release. Do not recycle until both decode and display consumers retire.

**Evidence scope:** Legacy scoped near 29.86 fps; general release pending.

<a id="op-firmware"></a>
## Original MTX firmware and independent track
**Operation ID:** `firmware` · **Units:** MTX → MSVDX → DRM

The MTX is a programmable embedded microprocessor used by MSVDX for video firmware/control. The original firmware interface is distinct from the host driver; loading firmware and communicating with it do not establish independently written replacement firmware or general-purpose compute.

**Architecture reference:** [msvdx.md](msvdx.md).

**Worked example:** A synthetic version/size check may verify the expected firmware envelope without interpreting its executable contents. It cannot tell whether a candidate command is compatible with that firmware.

**Verification strategy:** Preserve exact version matching, known public envelope and retained buffers. Original video path and independent kernel self-test are separate evidence; no decompiled firmware is needed for this reference.

**Evidence scope:** Independent R14 kernel self-test, actual decode pending.

<a id="op-prism"></a>
## PRISM-MTX auxiliary compute
**Operation ID:** `prism` · **Units:** MTX → MSVDX → DMA

PRISM-MTX proposes using an otherwise idle programmable MTX for bounded auxiliary tasks. It must remain experimental and separate from decoding, with exclusive ownership and safe return to the video firmware context. It is not a general interface to chipset-management processors.

**Architecture reference:** [msvdx.md](msvdx.md).

**Worked example:** For a candidate auxiliary job, measure host preparation+transfer+execution+completion; e.g. 2+3+1+2=8 ms total versus a 5 ms CPU baseline would be slower despite 1 ms embedded execution.

**Verification strategy:** Require independently established instruction/transport, one owned context, bounded task, safe interruption and video restore. No current public MTX compute capability is announced; never expose CMC programming.

**Evidence scope:** Experimental; do not present as supported compute API.

<a id="op-vaapi"></a>
## VA-API / Gallium Video integration
**Operation ID:** `vaapi` · **Units:** API → MSVDX → MTX → FENCE

A Gallium Video frontend translates VA picture/slice parameters into retained surfaces and a validated backend request. API entrypoint acceptance and actual accelerated decode output must be certified separately.

**Published source:** [vitrail_vc/mesa/src/gallium/drivers/vitrail/vitrail_msvdx_picture.h · vitrail_msvdx_picture_prepare](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_vc/mesa/src/gallium/drivers/vitrail/vitrail_msvdx_picture.h).

**Worked example:** A picture consisting of two slices with disjoint byte intervals [0,600) and [600,1024) requires 1,024 initialized bitstream bytes; invalid intervals must be refused before decode.

**Verification strategy:** Test profile/entrypoint negotiation, context geometry, multi-slice input, invalid references and real decoded surfaces. Historic legacy H.264 is not evidence of complete independent VA-API integration.

**Evidence scope:** Legacy H.264, independent integration pending.
