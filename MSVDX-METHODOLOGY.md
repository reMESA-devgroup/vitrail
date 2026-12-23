# Vitrail MSVDX — development methodology and provenance audit

**Status:** Draft for maintainer review (23 December 2026).  
**Scope:** Intel Poulsbo (GMA 500/US15W) MSVDX video decoding; not the SGX535 3D driver.  
**Authorship:** First-person project account, prepared with AI assistance; I am publishing it for maintainer review.

## 1. What I am proposing

I am developing an experimental Linux DRM/Gallium Video backend for the MSVDX hardware video decoder, tested principally on a Dell Inspiron Mini 12 (PCI 8086:8108, Atom Z520, i386 antiX). I want this investigation to be reviewable independently of Vitrail's 3D work.

I did not conduct a full clean-room development process. I consulted public licensed source, analysed historical binary drivers, developed and tested my own integration, and used generative AI during development. I cannot reconstruct an exhaustive chronological derivation history for each expression in the current source. I am documenting what I can substantiate, rather than retrospectively declaring the implementation uncontaminated.

This account supplements, and does not replace, my existing [MSVDX provenance](https://github.com/reMESA-devgroup/vitrail/blob/ebc08ea8ab554173dda7418db08031525dd7c555/MSVDX-PROVENANCE.md), [general provenance](https://github.com/reMESA-devgroup/vitrail/blob/ebc08ea8ab554173dda7418db08031525dd7c555/PROVENANCE.md), [Mesa provenance](https://github.com/reMESA-devgroup/vitrail/blob/ebc08ea8ab554173dda7418db08031525dd7c555/MESA-PROVENANCE.md) and command ledger. I am seeking guidance from Mesa and DRM maintainers; none of the evidence below constitutes their approval.

## 2. Separate hardware and review boundaries

| Component | My intended scope and boundary |
| --- | --- |
| MSVDX | Dedicated video decode engine; H.264 parameter translation, bitstream and command buffers, decoder firmware protocol, completion, reference pictures and NV12 surfaces. |
| SGX535 3D | Separate shader compiler (USSE/PDS), TA/ISP and rendering command streams, graphics state, GL/EGL/GLX. I do not rely on 3D shader or rasterization evidence in this video audit. |
| Linux DRM | Memory isolation, GEM allocation, address translation, submission validation, per-file job ownership, fences, recovery and lifetime. Some infrastructure is shared; shared code still requires its own provenance review. |
| Overlay2/KMS | Display-side consumption of decoded NV12. It is not the decoder, and display latch evidence does not establish DMA retirement. |
| Firmware | Separate vendor-supplied executable for the decoder's MTX processor. Its use, distribution and interface must be evaluated independently from the host driver. |

MSVDX can expose useful hardware decoding through Gallium Video and VA-API without implementing a graphics shader compiler. I intend to keep the video review series independently buildable, with a narrowly scoped DRM UAPI proposal. Separation reduces the scope reviewers must audit; it does not automatically establish provenance, remove shared-code dependencies, or establish that the video backend is acceptable upstream.

## 3. Versioned records available for review

All commit links below identify immutable snapshots rather than a moving branch.

| Record | What I can verify from it |
| --- | --- |
| [1569839d1321f2a1156854c9ebba155d824ab3c](https://github.com/reMESA-devgroup/vitrail/commit/1569839d1321f2a1156854c9ebba155d824ab3c) | Initial documentation baseline of the review branch. |
| [17021bc6f7811534b72c75700f8a087da5d5e9b9](https://github.com/reMESA-devgroup/vitrail/commit/17021bc6f7811534b72c75700f8a087da5d5e9b9) | Video-only review scope, codec/transport/support files and host checks; not a full installed driver. |
| [6dd696275d49c073970f736d9488fde661bd48ec](https://github.com/reMESA-devgroup/vitrail/commit/6dd696275d49c073970f736d9488fde661bd48ec) | Published command generation and provenance, including packet/state encoder files used in the data cross-check. |
| [ebc08ea8ab554173dda7418db08031525dd7c555](https://github.com/reMESA-devgroup/vitrail/commit/ebc08ea8ab554173dda7418db08031525dd7c555) | Documented VLC/register provenance correspondence. |
| [e31a76c2a7bad24c991fd7425f2d4cb64399074b](https://github.com/reMESA-devgroup/vitrail/commit/e31a76c2a7bad24c991fd7425f2d4cb64399074b) | Render-GPU publication; I do not use this 3D/2D work as video evidence. |

The experimental Render Recycle source archive originally reviewed was identified by SHA-256 `b2eb06b5fee7829455c5468930d2b84848f6f237a78c71d81ba0565f815937bf`. The public files are a selected review slice, not the complete experimental driver. A later EACCES audit archive has SHA-256 `533f5f50b90d9b7af6317d6ef430846e586bb40d9453c146075d1de57cd138d0`. Neither hash substitutes for a public, replayable source history.

I have also retained a separate Mesa/kernel integration series with 12 patches: the replay record identifies base `aef7195d4f0eb45087c1d3c2baa596595efe6d96`, tip `477d21cec6dbce6e4f1e749ad93f1108a7f12b93`, and final tree `313be70d2a77b35908c623c5106f2bf0a268fba7`. That local series and its module build are not the same as the small public review slice. Its paired 5.10.240 kernel module built offline with SHA-256 `32b7f9ee6caacf3715d3554655e5be99a714c408b6bd286b6df2e6d2fd01523d`; I have no physical qualification of that particular rebuilt module.

## 4. Public-source inputs and licensing

I used the public Intel/Imagination PSB video source, including the MRST H.264 implementation in the pinned AOSP revision [b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/). The following sources can be inspected directly:

| Source | Use and evidence |
| --- | --- |
| [src/mrst/psb_H264.c](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/mrst/psb_H264.c) | H.264 parameter handling, VLC table and register data, frontend/backend and RENDEC references. Git blob `17640269dda9d88140ca6048561764c6ac12eea1`; recorded decoded SHA-256 `d6936b9d77d427eb4c62297fe923f72da8bac16c8450fccf869a17f1f95c047f`. |
| [src/psb_cmdbuf.c](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/psb_cmdbuf.c) | Command families, bitstream handling, conditional records and register writes. Git blob `d3acca13ce8640572f4d08f94befdae5c1d81f12`; decoded SHA-256 `7c590bf05f2e762e0f369b664355573edc1a2e337c76ea411341dc89fd97e9cd`. |
| [src/psb_cmdbuf.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/psb_cmdbuf.h) and [src/psb_surface.c](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/psb_surface.c) | Command buffer and surface layout references. Exact field equivalence still requires checking. |
| [msvdx_defs.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_defs.h), [msvdx_offsets.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_offsets.h), [msvdx_vec_reg_io2.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_vec_reg_io2.h) | Register block, tagged address formula and VLC offsets independently reconstructed. Additional H.264, command and MTX headers account for the other checked offsets. |
| [Historical psb-kmp MSVDX kernel source](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_msvdx.c) | Public legacy host/kernel protocol reference; the precise correspondence to my selected ABI requires review. |
| [Linux gma500 v5.10](https://github.com/torvalds/linux/tree/v5.10/drivers/gpu/drm/gma500) | Existing DRM/GEM/KMS driver base and hardware integration. Preserve file-specific GPL and copyright notices. |
| [Mesa 25.2.0](https://docs.mesa3d.org/relnotes/25.2.0.html), [Gallium source organization](https://docs.mesa3d.org/sourcetree.html), [libva](https://github.com/intel/libva) | Stable architectural interfaces and licensed userspace baseline; integration is not a new VA frontend. |
| [Intel US15W datasheet](https://www.mouser.com/pdfdocs/82US15Wdatasheet.pdf) | Platform documentation, not a license to republish all proprietary firmware or driver material. |

The two inspected PSB C files carry Intel (2011) and Imagination Technologies Limited UK notices and MIT-style permission terms, including the named author where present. I have retained the original notices in my two command encoder files and in the VLC reference table. The reviewed Mesa source subset carries MIT notices; the reviewed Linux source has GPL-2.0-only notices and historical Intel/Tungsten attribution. I need to verify individual file notices and license compatibility for the **complete** proposed series, including headers and generated data. A repository's general license is not sufficient evidence for every historical file.

MRST is not necessarily identical to Poulsbo. A public reference can explain a field or table but does not by itself qualify the corresponding hardware behavior on my target.

## 5. Methods I actually used

| Method | Evidence and scope | Limit |
| --- | --- | --- |
| White-box examination of licensed code | PSB C sources and hardware headers above; Mesa Gallium API and Linux kernel source. I compared named fields, tables and command families. | Not a complete per-line reconstruction of the implementation's history. |
| Static analysis of binary drivers | Historical Dell video driver decompilation consulted; later literal-data comparison with Dell and Cisco video ELF objects. | I have no complete log mapping every decompiler consultation to each implementation change. The literal test was not a trace of binary execution. |
| Black-box functional tests of my own driver | H.264 inputs exercised through VA-API, output NV12 and presentation timestamps compared to a reference decoder; malformed input and admission tests. | Some references are from retained logs; tests on my driver do not establish the exact behavior of the old proprietary driver. |
| Register and completion observation | Physical kernel logs captured decode completion (C0), timeouts, admission, mappings and IRQ state; separate Overlay2 register-bank/latch observations. | These are observations of my test paths, not a complete proprietary command capture or a proof that DMA is idle. |
| Differential testing | Public-source reconstruction versus my encoded data versus the two binary data regions; independent reference-decoder frame hashes versus hardware output. | Data equality and output equality are separate from source attribution and legal review. |
| Reproducible host/emulated validation | C fixtures for serialization, ABI layout, bounds, role-specific relocations, failure propagation and lifecycle; native and i386 builds. | Host or QEMU tests do not execute the SGX/MSVDX hardware. |

Some of these techniques are compatible with a clean-room process: public-source-first investigation, observation-based specifications, isolated fixtures, exact comparisons, and separate hardware validation. I used several of them. I did **not** establish an enforceable observer/implementer boundary at the beginning of the project, preserve complete exposure logs, or arrange independent implementation by people who had never seen restricted material. I therefore do not claim that the historical project met a traditional clean-room standard.

### Binary consultations

* Dell `psb_drv_video.so`: Intel GMA 500 5.0.1.0046, ELF32 i386 stripped, 188,948 bytes, SHA-256 `f0103b67f8c7bc522fe67bdb0d0fc47c0e15cd1a08963aebe07e1a1176c6495b`. I consulted its decompiled representation as a historical reference for the video command path. I cannot honestly identify the exact origin of each of the remaining message/field encodings from my records. This old driver exposes VA ABI 0.29 and relies on old TTM/libdrm interfaces; it is not a drop-in component of modern Mesa.
* Cisco Cius 9.2(2)-49 `pvr_drv_video.so`: ELF32 i386, SHA-256 `26131be781dcc2587ffafd6246ae0517854fae7fcd78897da591e831c71c2ddc`. I used its data as a second historical consistency check. I have not established that it was the original source of any individual encoder beyond that recorded correspondence.
* The Cius `libwrs_omxil_intel_mrst_psb.so` did not contain the two complete contiguous VLC sequences in the recorded comparison. Negative results are not evidence that it contains none of the relevant values.
* I separately investigated the MTX/firmware protocol. **I derived Vitrail's RENDEC encoding from my analysis of MSVDX firmware.** This is my historical account, not an independently reproduced attribution. Public PSB Video contains related RENDEC operations, but I have not established the exact encoding's independent public-source derivation. I do not treat this research, or SGX-related decompilation, as licensed source for the decoder. The external 0.30 firmware image recorded in my existing provenance is 15,564 bytes, SHA-256 `61e799209466adbfbad9202611c3d496e6e253472118870b07f16807d4345c55`. I do not include that image in the reviewed source. I have not established that the specific firmware image used for my RENDEC analysis was this exact recorded image, or recovered a contemporaneous instruction/file-offset record. I must establish its permitted distribution separately.

I cannot substantiate the proposition that no proprietary MSVDX source was ever disclosed somewhere, nor does an absence of known leaks establish origin. I do not rely on either assertion.

## 6. Command/data provenance: what is demonstrable

My accompanying [command provenance](vitrail_vc/COMMAND-PROVENANCE.md) enumerates the command families and each exact tagged VLC register/value pair. The strongest concrete result is:

| Data | Dell file offset | Cisco file offset | Match |
| --- | --- | --- | --- |
| 22 register/value pairs | 0x22000 | 0x487e0 | 176/176 bytes |
| 520 little-endian 16-bit VLC words | 0x220c0 | 0x488c0 | 1,040/1,040 bytes |

The combined output SHA-256 is `897054ff3dafb268cc0ea5384e7243cfd2408c6d0da11af9d0dc25a8e92652b0`. The public PSB table and tag/register headers independently reconstruct these same 1,216 bytes. I also checked 12 register offsets against public headers. The register-pair command header was excluded from the exact comparison. The test ran my encoder on a host, not the historical binaries or the hardware.

This establishes a documented licensed reference for those data values and the address sequence. It does not establish where I first learned each value, the provenance of surrounding code, or the complete firmware protocol.

Remaining unresolved items include render-message ID and field packing, SR_SETUP and BITSTREAM_DMA variants, conditional-skip/DMA control words, LLDMA descriptor fields and preload arithmetic, precise RENDEC length/order (firmware-derived in my historical account; exact firmware offsets and independent equivalence still unresolved), FE/BE field encodings, stride and surface/ref state templates, and relocation locations. I will not assign a binary source to an item without a traceable record. The public PSB semantic counterpart and an exact correspondence are different evidence levels.

My UAPI is also version-specific. The historical 5.10.240 review track uses command numbers 27/28, a 72-byte submit record and sync-file fence; a later review includes retirement-related work. Another experimental CB track uses commands 0x21–0x23 and syncobj, with different records and capabilities. I cannot combine them by assuming that similar ioctl names are ABI compatibility. Public UAPI mirrors, kernel registration and userspace must be reviewed together.

## 7. AI involvement and safeguards

I used AI assistants to help analyse technical references, propose code, debug, prepare tests, and write documentation. My existing Mesa provenance estimates AI contribution at approximately 61% across Vitrail; this is a project-level estimate, not a measured MSVDX-specific percentage. I cannot reliably quantify authorship or model contribution by function. I cannot determine the full content of model training datasets, nor do I retain a complete prompt/output ledger capable of ruling out exposure to restricted material.

The review and documentation itself also used AI assistance. I will personally check its claims before signing or submitting it. I do not treat AI paraphrasing, rewriting, a different implementation language, or code formatting as evidence of independent provenance.

Controls I can substantiate:

* I published a limited video review slice without the OEM driver binaries or their disassembly, with explicit provenance disclosures and retained original notices for the known PSB material.
* I verified exact data against licensed public source independently of the binary objects. I stored hashes and pinned the reference revision.
* I kept physical, host, and emulated evidence distinct. I preserved original experimental artifacts and reported failed paths rather than promoting unsupported features.
* I did not make the proprietary historical driver a runtime dependency of the new Mesa backend.

These controls do **not** prove that no protected expression entered the source. Missing controls include a contemporaneous contributor/source exposure register, systematic similarity review against material known to be restricted, per-function authorship and AI-input records, and separation of researchers from implementers. I need to review those gaps before any upstream-bound contribution. I will not use similarity scans as the sole test of provenance.

## 8. Independent physical validation and limits

I audited the retained evidence packages, including verified archive hashes and the per-file SHA-256 manifests. For the four later Main/High test runs I compared the actual and reference framehash records, including timestamps. These are historic physical results from my Mini, not new hardware tests conducted for this document and not proof that the selected public review commit produced them.

| Trial | Physical result | Limits |
| --- | --- | --- |
| Main and High, 1280×720, 120 frames each | Each 120/120 NV12 hashes and PTS matched. Kernel logs report 120 C0 completions, one session and retained pool (18,284,544 B). | Input 30 fps is not measured decode throughput. DMA stop not established. These later Mesa 27.0-devel tests do not qualify the earlier Baseline-only submission. |
| Main and High, 320×240, 4,096 frames each | Each 4,096/4,096 NV12 hashes and PTS matched, 4,096 C0 completions, one session, retained pool 5,271,552 B. | Does not validate all H.264 features or workloads, zero-copy display, or DMA retirement. |
| Constrained Baseline timeout control, 1920×1088 | Control video matched; deliberately withheld completion in job 2 caused `-ETIMEDOUT` (about 1,006 ms). No output frame was published; new render-node open returned ENODEV. Xorg continued responding on same boot. | Artificial fault injection, not spontaneous DMA hang. Does not establish rearm, DMA stop, or new graphics-client availability. |
| Overlay2 1080p24 latch experiment | Recorded decode of three frames without errors, two selected hardware surfaces, observed register bank transitions and parking. | Result explicitly `PASS_LATCH_ONLY_DMA_RETIREMENT_NOT_PROVEN`. Both buffers retained. Not proof of sustained playback, display image equality, safe reuse, continuous KMS/Wayland, or A/V timing. |

I retain the following evidence identifiers; I will publish appropriately reviewed, reproducible logs and input provenance with a corresponding source version before asking for upstream qualification.

| Artifact | SHA-256 / run identity |
| --- | --- |
| MSVDX-720p-Provas-Main-High.tar | `d810988d1e16dddea7082be9e6eaffec3aaf2df9668ca85326cf47ceec698a3d` |
| MSVDX-main720-poolfix-768e810c.tar.gz | `fe63b501e49698d7c15f14246af8d3a0ed86307f54bff5b4224e441041eb0117`; boot `768e810c-d6b0-4ec6-9d42-5e2a089c67a2` |
| MSVDX-high720-poolfix-a9ca71dc.tar.gz | `0a1c80b5d13d2dc9bb0771f37154c568fd2dddf2181ad848baa2285812404457`; boot `a9ca71dc-99bf-4c52-910d-b1d4df76648d` |
| MSVDX-B4096-Provas-Main-High.tar | `9b179d682bd6fea406dd7b20bba71fb0ace262873ac8fd6de5778108293aa057` |
| MSVDX-main-B4096-e743800e.tar.gz | `3f325e31abbac92eb15a9b6009e34147c9d3b1786205827919fbdb644e3724e8`; boot `e743800e-9cd8-4d77-b9cc-f0157a35fde7` |
| MSVDX-high-B4096-9b1840d6.tar.gz | `c47e299246457c24bc811041d72720cd60ae89e0758f776c4459f1e7d72ce385`; boot `9b1840d6-dc03-4c6c-8e8f-8f7780952a1e` |
| MSVDX-CB-timeout-Mini12.md | `53a49a8bc81689b3bed38c57cf1528a5b0e4adc6da0d984625c2ae740060ef3f`; kernel Build ID `62168a88b6e341590344821c5ef91fbb9e4ab727` |
| Vitrail-Overlay2-Mini12-1080p-Latch-868440ad.tar.gz | `574507aaf00c25915704cb9e6615a0b707a6572e217ffa872b9fc49fc66909f2`; boot `868440ad-2755-4ccb-8f59-47da18bfec27` (identified in inventory; not re-executed or re-extracted for this draft) |
| reMESA-MSVDX-Overlay2-evidence-inventory.md | `e3f4ec20f68e6ce1fe2cbd8a9763b4125ef93a2eb59c48db41b1accd34595bbd` |

Some earlier long runs had divergent NV12 hashes and other incomplete results. I do not erase them because later runs passed. Different profiles, stream features, kernels and build variants require separate accounting. I limit the public review to the stated progressive, 8-bit, single-slice Baseline/Constrained Baseline I/P scope; I do not infer Main, High, complete VA-API or KMS support from newer experimental tests.

## 9. What functional evidence does and does not establish

A physical decoder output matching a separately computed output is strong evidence of functional correctness for that input and build. It does not establish legal independence, the copyright status of a table or firmware, provenance of a literal, or eligibility under a project's contribution policy. Likewise, a public MIT source correspondence identifies an available licensing basis for a particular fragment, not automatic approval of an entire implementation. Copyright, patent, firmware redistribution and contribution-policy questions are distinct; this document does not provide legal clearance.

The public review still requires the precise source and build identities for physical trials, a complete dependency/notice inventory, publication of reviewable fixtures where permitted, and review of the UAPI against the [DRM open-source userspace requirements](https://docs.kernel.org/gpu/drm-uapi.html#open-source-userspace-requirements). I will not represent the experimental code as an accepted upstream solution.

## 10. Recommended corrective work and clean-room model

I would first pursue a **component-scoped, auditable public-source-first process**, with strict two-role separation for unresolved binary-informed components. This makes more sense for reMESA than retrospectively describing the entire project as clean-room.

1. Preserve the historical implementation and classify its source, binaries, fixtures, logs and AI contributions. Freeze the experimental review base; do not silently change its history.
2. Identify a licensed public source for each hardware fact and reused block. Preserve notices and record exact revision, symbol, license and transformation. Reuse MIT-licensed code within its terms; an unnecessarily independent rewrite of a proven public table does not add provenance.
3. Quarantine components for which I cannot establish a satisfactory source history. For these, assign observation/specification and implementation to separate people. Observers document independently testable interface facts from permitted material and authorized hardware observations, not translated stock-driver source or pseudocode. Have reviewers approve the specification.
4. A separate implementer, without exposure to restricted binaries/decompilation or affected experimental code, writes an implementation using the approved specification and licensed public source; maintains contemporaneous source/commit logs; uses independently authored tests. Record exposure declarations and do not move ambiguous material across the boundary. If I cannot recruit genuinely independent maintainers, label that limitation rather than claiming separation.
5. For the upstream-bound reimplementation, I would avoid generative-AI implementation/specification assistance until the maintainers explicitly clarify their expectations. This is a proposed safeguard, not a claim about Mesa's general policy. Build and exercise the replacement against public test vectors, then independently validate it on physical hardware.
6. Request review of the method first, then a small video-only DRM/Mesa series. If a component cannot meet the agreed evidentiary threshold, omit it or keep it experimental.

The [Asahi Linux reverse-engineering/copyright policy](https://asahilinux.org/copyright/) is a useful example of a project-specific approach to evidence and exposure without assuming a universal traditional clean-room process. Its [LLM policy](https://asahilinux.org/llm-policy/) is a separate contribution rule. I do not assume that either automatically applies to Mesa or that my prior methods satisfy them. My [MSVDX RFC discussion](https://gitlab.freedesktop.org/mesa/mesa/-/work_items/17362) is a request for maintainer guidance, not acceptance.

**My recommendation:** retain MSVDX as a separately reviewable video project, use licensed public sources as the default, and reserve a genuine independent clean-room reimplementation for the unresolved binary-informed paths. I would apply the same evidentiary discipline to SGX 3D independently, without using the MSVDX findings to justify 3D provenance. This is a forward-looking plan, not a retroactive certification.
