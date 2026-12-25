# MSVDX, MTX and overlay

## Temporal ownership and video/display independence

Video decoding produces images with dependencies across pictures. A reference image can be required for a later prediction even after its display interval ends. A display consumer may hold a decoded image after the decoder no longer needs it. Consequently the allocator must track decoder reference ownership and display ownership separately. Two completion events can refer to the same allocation at different moments; the current generation must match before releasing any resource.

A hardware decoder also requires bitstream bounds, surface pitches/plane offsets, complete initialized descriptors and a target-specific control transport. Firmware response names alone do not establish a compatible message grammar. Confirm the exact historical public-source target before implementing any command, and keep the independent reconstruction separate from legacy physical evidence. See [MSVDX](msvdx.md) for an NV12 numerical example and [video flows](flows-video.md) for ownership transitions.

[Source reference](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/MSVDX-PROVENANCE.md) · [Implementation and evidence](msvdx.md) · [Interactive hardware atlas](assets/hardware/index.html)

These entries describe operation-level contracts. The API and general architecture are documented separately from the bounded Vitrail implementation and actual SGX535 evidence. Hardware register/command bits are included only when already independently established; a software state name is not itself a hardware register.

## H.264 sequence/picture/slice parameters
**Operation ID:** `h264` · **Units:** MSVDX → MTX → DMA

Parse SPS/PPS, slice type and references via codec frontend, build compatible typed buffers. Independent transport must use verified public ABI.

**Implementation anchor:** VA-API/Gallium Video plus historical public PSB video headers and separately tracked independent reconstruction. Never equate the prior working firmware/legacy decode path with the new independent implementation.

**Evidence / limits:** Legacy physical H.264, independent R10–R16 not physical decode.

**Failure modes and oracle:** Incorrect slice params, bitstream offset, missing references. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## CAVLC / CABAC and VLC tables
**Operation ID:** `entropy` · **Units:** MSVDX → MTX → DMA

Entropy code handling depends on profile and hardware transport; public table provenance must be tracked. Legacy tests distinct from independent decoder.

**Implementation anchor:** VA-API/Gallium Video plus historical public PSB video headers and separately tracked independent reconstruction. Never equate the prior working firmware/legacy decode path with the new independent implementation.

**Evidence / limits:** Legacy CABAC proof, independent public table validation.

**Failure modes and oracle:** Decode mismatch, unsupported profile, wrong VLC table. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## DPB, reference surfaces and reordering
**Operation ID:** `references` · **Units:** MSVDX → MMU → FENCE

Keep reference pictures alive with correct order/field state until no longer used by hardware or output; match decoded timestamps.

**Implementation anchor:** VA-API/Gallium Video plus historical public PSB video headers and separately tracked independent reconstruction. Never equate the prior working firmware/legacy decode path with the new independent implementation.

**Evidence / limits:** Legacy bounded decode; independent lifetime pending.

**Failure modes and oracle:** Wrong frame order, overwritten reference, late DMA. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## MTX message ring & responses
**Operation ID:** `message` · **Units:** MTX → MSVDX → DMA → FENCE

Historical public ABI models 32-byte render message, completion/failure/panic. Check room before publishing write index and signal; exact firmware variant still needs proof.

**Implementation anchor:** VA-API/Gallium Video plus historical public PSB video headers and separately tracked independent reconstruction. Never equate the prior working firmware/legacy decode path with the new independent implementation.

**Evidence / limits:** R12–R16 host/kernel transport; no independent hardware decode.

**Failure modes and oracle:** Queue overflow, panic, EIO, stale fence. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## LLDMA descriptors
**Operation ID:** `lldma` · **Units:** DMA → MSVDX → MTX → MMU

Public 32-byte descriptor is known; fields with unresolved source semantics remain unused. Producer offset, length unit and MMU group need evidence.

**Implementation anchor:** VA-API/Gallium Video plus historical public PSB video headers and separately tracked independent reconstruction. Never equate the prior working firmware/legacy decode path with the new independent implementation.

**Evidence / limits:** Independent public structure tests only.

**Failure modes and oracle:** Wrong pointer, length, mapping group, global halt. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## RENDEC and decode memory
**Operation ID:** `rendec` · **Units:** MSVDX → DMA → MMU

Separate public register/table references from unqualified field semantics; reserve aligned resources and lifetime before any physical start.

**Implementation anchor:** VA-API/Gallium Video plus historical public PSB video headers and separately tracked independent reconstruction. Never equate the prior working firmware/legacy decode path with the new independent implementation.

**Evidence / limits:** Public references partial; no complete independent ABI.

**Failure modes and oracle:** Memory corruption, timeout, chipset hang. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## NV12 surfaces and planes
**Operation ID:** `nv12` · **Units:** MSVDX → MMU → DISPLAY

Check Y and interleaved UV plane offsets, pitches, dimensions, backing and producer fence. Keep surface until display consumer finishes.

**Implementation anchor:** VA-API/Gallium Video plus historical public PSB video headers and separately tracked independent reconstruction. Never equate the prior working firmware/legacy decode path with the new independent implementation.

**Evidence / limits:** Legacy physical zero-copy 720p30 path.

**Failure modes and oracle:** Chroma shift, stride mismatch, premature surface reuse. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Overlay2 and presentation timing
**Operation ID:** `overlay` · **Units:** DISPLAY → MSVDX → FENCE

Program compatible plane only after decode retirement; correlate latch/flip with previous buffer retirement and audio PTS.

**Implementation anchor:** VA-API/Gallium Video plus historical public PSB video headers and separately tracked independent reconstruction. Never equate the prior working firmware/legacy decode path with the new independent implementation.

**Evidence / limits:** Legacy scoped near 29.86 fps; general release pending.

**Failure modes and oracle:** Tearing, A/V drift, prior buffer still live. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Original MTX firmware and independent track
**Operation ID:** `firmware` · **Units:** MTX → MSVDX → DRM

Treat original firmware as opaque ABI; redistribution needs permission. Research from public licensed sources only; do not mix former firmware-derived material.

**Implementation anchor:** VA-API/Gallium Video plus historical public PSB video headers and separately tracked independent reconstruction. Never equate the prior working firmware/legacy decode path with the new independent implementation.

**Evidence / limits:** Independent R14 kernel self-test, actual decode pending.

**Failure modes and oracle:** ABI mismatch, rejected header, opaque EIO. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## PRISM-MTX auxiliary compute
**Operation ID:** `prism` · **Units:** MTX → MSVDX → DMA

Separate research path when video engine idle; prove ownership, transfer cost, completion and return to video before performance claims.

**Implementation anchor:** VA-API/Gallium Video plus historical public PSB video headers and separately tracked independent reconstruction. Never equate the prior working firmware/legacy decode path with the new independent implementation.

**Evidence / limits:** Experimental; do not present as supported compute API.

**Failure modes and oracle:** Interference with decoder, bandwidth, failed handoff. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## VA-API / Gallium Video integration
**Operation ID:** `vaapi` · **Units:** API → MSVDX → MTX → FENCE

Validate frontend profile capabilities, create buffers/surfaces, submit/sync, export DMA-BUF only after qualified decode.

**Implementation anchor:** VA-API/Gallium Video plus historical public PSB video headers and separately tracked independent reconstruction. Never equate the prior working firmware/legacy decode path with the new independent implementation.

**Evidence / limits:** Legacy H.264, independent integration pending.

**Failure modes and oracle:** DDI mismatch, VA initialization, context ownership. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.
