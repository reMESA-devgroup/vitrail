# Vitrail - independent MSVDX reconstruction: source provenance

This document describes the **new, separate public-source reconstruction**, currently a private engineering candidate pending source publication and physical qualification, not the historical Vitrail video backend that has decoded H.264 on the Dell Inspiron Mini 12. Hardware results from the historical backend do not establish functionality or provenance of the reconstruction.

## Source boundary

The reconstruction uses only verified, publicly licensed Intel/Imagination `psb_video` and historical Poulsbo kernel sources for implementation references. Standard VA-API declarations are used solely to define the public interface and test inputs. The new source is separately authored; this is not a claim of certified clean-room provenance or upstream acceptance. No proprietary driver implementation, firmware analysis, decompiler output or unrelated project implementation is a source for this reconstruction.

Public sources pinned and reviewed:

- [Intel/Imagination psb_video, fabbb665d0e0aa1c4286acd423cc1e572d10d684](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/fabbb665d0e0aa1c4286acd423cc1e572d10d684/) - public command-buffer helpers, H.264 parameters, and register/firmware-interface declarations. Original Intel and Imagination Technologies copyright and permissive license retained.
- [Intel/Imagination psb_video, b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/mrst/psb_H264.c) - public MRST H.264 slice, picture, reference, VLC and PRELOAD descriptions; source blob `17640269dda9d88140ca6048561764c6ac12eea1`. This is a related generation, not a proven specification of the Mini's firmware.
- [Original Intel/Imagination PSB Video producer, official AOSP commit `7e8d39a9d261ff6b5256d7cf9c7a127947b2b2a5` (2010-04-17)](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/7e8d39a9d261ff6b5256d7cf9c7a127947b2b2a5/src/psb_cmdbuf.c) — source blob `efc043017b151bd1e1e2fdbb157770e576ccbd8b`. I located the original host command producer in the official PSB Video history, with its Intel/Imagination permissive notices. The matching H.264 source and command, RENDEC, DMA and register declarations are recorded with exact hashes in the private R31–R33 checkpoint manifest. No proprietary firmware analysis or decompilation was used for this reconstruction.
- [Historical Poulsbo kernel source, 98b5307e5158a9ac401b29128ddd1184ae06b4d7](https://github.com/gregkh/psb-kmp/tree/98b5307e5158a9ac401b29128ddd1184ae06b4d7) - independently reviewed public `psb_msvdx.c`, `psb_msvdx.h`, and `psb_msvdxinit.c` carry the 2007 Intel/Imagination permissive notices; the historical `psb_drm.h` is GPLv2 and is treated separately. Git blob IDs: `74850a565c7d0a4570d0dfa8e70587838130709f`, `455791bb8a4e52591e0ad93f57082501deb73e3c`, `d9234460f4598ad3d53c089f561ec87dc55ed202`, and `3f0b52ea70a2cf1991980fe2e2adf62bea53e1f5` respectively.

The checkpoint source map identifies per-file provenance, exact source blobs and the public producer or declaration for each admitted field. Original third-party notices and licenses must accompany any distributed material derived from these sources. Later-generation command recipes and historical Poulsbo envelopes are kept distinct; similarity does not imply compatibility.

## What the reconstruction contains

R25 provides typed host-only and symbolic recipes for ordinary progressive H.264 picture and slice metadata, short-term references, weighted prediction, public FE/BE parameter fragments, linear NV12 resources, VLC data, selected linked-list descriptor encodings, and ordered multi-slice pictures. The legacy 520-word VLC table is public Intel/Imagination data, not a newly invented table. Its little-endian word SHA-256 is `251e799f9256dac2055c05ed3e4025c4389feea4ccac1cda4224edfbc202a1b9`. Its original notice is retained.

R26 adds a host-only transaction API that copies VA-API parameter metadata across successive RenderPicture-style buffer lists, rejects malformed additions atomically, and permits finish only after pending slice metadata has been associated with a data object. It does not access compressed buffers, submit anything, claim GEM/MMU ownership, or grant execution permission. No new external implementation source was imported. The transaction policy is local, rather than a claimed hardware limit.

## Validation and limits

R25 prior archived host/i386 QEMU evidence reports 516 accepted picture recipes and 15 atomic refusals, plus a four-slice VA-format ingestion test with 12 refusals. R26's new host C test on the Acer passed 11 cases and 22 refusals. These results are software tests, not new physical H.264 decoding.

R27–R33 extend the VA metadata transaction to ordered I/P/B slices, original 2010 RENDEC framing, a symbolic single-segment command allocation and a typed handle/RENDER recipe. The earlier missing producer was located in the official 2010 history. I keep that generation's command producer and register-pair grammar paired with its own declarations, rather than combining them with later-generation compact register commands. The public sources establish the RENDEC destination conversion and symbol counts, LLDMA shifted relocation, EXT_SA role mapping, register-pair grammar and conditional VLC count. The exact 520-word VLC table and 22 register-pair values agree across the two public revisions. Structural compatibility with the historical kernel RENDER envelope is confirmed by source comparison, not by physical execution.

- R32: 1,948 symbolic command allocation models, 13,637 atomic refusals and four synthetic descriptor size boundaries.
- R33: 1,948 symbolic handle/RENDER models and 21,428 atomic refusals, including owner/epoch and span checks on synthetic inputs. The RENDER envelope is modeled independently of real kernel ownership, addresses and execution.

Both passed Linux x86-64, ASan/UBSan (LeakSanitizer unavailable), and Debian 12 i386/QEMU Atom N270; R29–R32 regressions were repeated successfully. These are software results. No actual GPU address was resolved, no ioctl was issued to the decoder and no hardware decoding is claimed. 

Active firmware compatibility, exact payload generation pairing, real parent power/clock ownership, kernel RENDER binding, GEM/MMU lifetimes, DMA retirement, and safe physical decode remain unresolved. VA frontend integration, video export and Overlay2 remain separate release gates.

No proprietary firmware is included in the new source, and no replacement firmware or accelerated decoding capability is claimed. Any future runtime use of external firmware must be separately qualified and documented under its own license.

## Historical work

The prior provenance remains valid for the historical experimental backend, whose firmware and research references were disclosed separately. It is retained exactly as [MSVDX-PROVENANCE-LEGACY.md](MSVDX-PROVENANCE-LEGACY.md) (original public blob `fab68790406caae9eb8a724723bd9195db06f8e1`). The historical material, contributor notices, and [PROVENANCE.md](PROVENANCE.md) are not superseded by the new source boundary.

**Status:** independent experimental reconstruction; not a production VA-API driver, not physically qualified, and not a claim of compatibility or licensing approval for previous revisions.
