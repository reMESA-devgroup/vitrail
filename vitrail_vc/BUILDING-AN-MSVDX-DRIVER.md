---
title: Building an independent MSVDX driver
aliases:
  - MSVDX Driver Handbook
  - Poulsbo Video Driver Development
tags:
  - msvdx
  - drm
  - gallium
  - vaapi
  - driver-development
  - reverse-engineering
status: living-technical-handbook
audience: independent-developers
---

# Building an independent MSVDX driver for Poulsbo

**A practical knowledge base for independent developers, students, and hardware researchers**  
23 December 2026. Written to be read on GitHub or imported into Obsidian. It is not a Mesa submission document.

> [!NOTE]
> **Who this handbook is for:** I wrote this for anyone who wants to build their own MSVDX driver, whether as a standalone experiment, a distribution driver, or a Gallium backend. You do not need to be a Mesa contributor. For a separate discussion of Vitrail's development history, consult [MSVDX-METHODOLOGY.md](../MSVDX-METHODOLOGY.md) and [COMMAND-PROVENANCE.md](COMMAND-PROVENANCE.md).

## Visual architecture

> [!NOTE]
> I maintain color-coded [Data Flow Diagrams (DFD)](../ARCHITECTURE-DFD.md#dfd-4--msvdx-h264-decode) for the MSVDX decoder and shared presentation. The diagrams use external entities, processes, labelled data flows and buffer stores. The separate [SGX535 driver handbook](../vitrail-3D/BUILDING-AN-SGX-DRIVER.md) covers the graphics engine and DDK.

## Start here — map of knowledge

- **First contact:** [Scope](#1-scope-and-starting-point) · [Sources](#2-sources-provenance-and-tools) · [Hardware glossary](#12-hardware-map-and-glossary)
- **Design:** [Repository tree](#8-developer-repository-detailed-proposed-tree) · [Architecture](#4-architecture-and-lifetime) · [Kernel and memory](#14-kernel-job-and-resource-notes) · [Firmware and commands](#15-firmware-protocol-and-command-encoder-notes)
- **Implement:** [Milestones](#5-implementation-milestones) · [Gallium video](#16-video-codec-and-surface-notes) · [Build and tooling](#9-tools-what-to-install-why-and-what-to-record) · [Build workflow](#10-build-workflow-with-isolation-and-evidence)
- **Verify:** [Test laboratory](#17-validation-laboratory) · [Debugging map](#18-debugging-map) · [Evidence schemas](#11-minimal-reproducibility-schemas)
- **Present:** [DMA-BUF and Overlay2](#19-prime-display-and-av-sync-notes) · [Performance](#g-throughput-and-av-timing)
- **Ship:** [Release and packaging checklist](#20-first-release-checklist) · [Knowledge-base workflow](#21-how-i-maintain-the-notes)

```mermaid
flowchart TD
  A[Hardware identification] --> B[Public sources and facts]
  B --> C[Kernel discovery and UAPI]
  B --> D[Firmware protocol]
  C --> E[Memory and job validation]
  D --> F[Command encoders]
  E --> G[Bounded submission]
  F --> G
  G --> H[First NV12 output]
  H --> I[Gallium and VA-API]
  I --> J[Reference decode and isolation]
  J --> K[DMA-BUF export]
  K --> L[Overlay2 and retirement]
  L --> M[Sustained playback]
  J --> N[Independent release]
  M --> N
```

> [!IMPORTANT]
> These links are learning dependencies, not proof that each feature is implemented. My historical research and your independent implementation must remain distinguishable. Begin with observable, licensed facts and add support only when you have independently verified the corresponding behavior.

## 1. Scope and starting point

I recommend beginning with the dedicated MSVDX video engine in Intel US15W/Poulsbo (GMA 500, PCI 8086:8108), not with SGX535 graphics. This guide describes an implementable architecture and an evidence-driven qualification plan. It is not a ready-to-run hardware register programming recipe. The missing register and command details identified in my methodology must be independently established before enabling them.

Start with progressive 8-bit 4:2:0 H.264 Constrained Baseline, one slice, I/P pictures and NV12 output. Do not advertise Main, High, multiple slices, interlacing, weighted prediction, or a particular maximum resolution merely because a historical driver appears to support it. Extend the qualified feature set one independently tested capability at a time.

## 2. Sources, provenance and tools

The starting corpus I recommend is:

- [Public PSB Video source, revision b89bcc9ae](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/): begin with `src/mrst/psb_H264.c`, `src/psb_cmdbuf.c/.h`, `src/psb_surface.c` and the corresponding `src/hwdefs/` headers. Read and preserve each file's notice.
- [Public historical PSB kernel implementation](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_msvdx.c): compare host/firmware protocol and device lifetime, establishing the license and hardware-generation applicability of each reused fragment.
- [Linux gma500 source (v5.10)](https://github.com/torvalds/linux/tree/v5.10/drivers/gpu/drm/gma500), [DRM UAPI and userspace requirements](https://docs.kernel.org/gpu/drm-uapi.html), [DRM memory management](https://docs.kernel.org/gpu/drm-mm.html), [DMA-BUF](https://docs.kernel.org/driver-api/dma-buf.html), [sync_file](https://docs.kernel.org/driver-api/sync_file.html).
- [Mesa 25.2.0](https://docs.mesa3d.org/relnotes/25.2.0.html), [libva](https://github.com/intel/libva), [FFmpeg](https://ffmpeg.org/): study the Gallium Video interface, VA frontend and independent reference decoding.
- [MSVDX H.264 review slice](https://github.com/reMESA-devgroup/vitrail/tree/6dd696275d49c073970f736d9488fde661bd48ec/vitrail_vc): useful to understand the experimental architecture; **not a provenance-cleared source for an independent clean-room implementation**. A clean implementer should not be given unresolved portions of this tree.

I would use Git, a C compiler, Meson/Ninja, libdrm/libva development packages, an i686 cross compiler where needed, native and i386 sanitised fixtures, FFmpeg, vainfo, and authorised physical hardware. QEMU is valuable for ABI/serialization and failure fixtures; it does not emulate Poulsbo MSVDX execution. A second computer for SSH, archives and recovery is useful.

Before writing an encoder, keep a fact register: public source URL and commit; symbol/field/mask; original notice; observation ID; uncertainty; test; and the implementation commit. When a fact is not available in licensed material, keep the item unresolved or use an independently reviewed observation/specification process. Do not use a generated approximation of proprietary source as a specification.

## 3. Proposed project organization (not a description of the existing tree)

```text
msvdx/
  docs/
    methodology.md        # source exposure and role boundaries
    hardware-facts.md     # one row per verified hardware contract
    uapi.md               # version, structs, units and ownership
    test-matrix.md        # case, build identity, expected and actual
  kernel/
    uapi/                 # public DRM header proposal
    device/               # platform bind, power, IRQ, firmware admission
    memory/               # GEM, mapping, reservations, refcounts
    submit/               # validated job construction and completion
  mesa/
    video/                # Gallium video capabilities and codec
    h264/                 # picture/slice parameters, reference state
    transport/            # explicit serializers, relocations, submission
    surfaces/             # NV12 plane layout and export
  display/
    overlay/              # separate KMS plane and lifetime validation
  tests/
    abi/
    unit/
    negatives/
    physical/
    integration/
  evidence/
    manifests/            # source/binary/input hashes and device IDs
    results/              # raw logs, timestamps and frame hashes
```

For a driver built against Linux DRM and Mesa, these components can eventually be integrated into their corresponding source trees. An independent project may maintain its own repository and patch series. Avoid installing conflicting parallel headers. Keep display and decode as different submissions and different validation series.

## 4. Architecture and lifetime

```text
Application / FFmpeg / GStreamer
            |
          VA-API
            |
    Mesa VA frontend (state tracker)
            |
      Gallium Video codec
       |              |
  H.264 parameter    NV12 video buffers
  translation         (GEM resources)
       |              |
  typed command writer + relocations
            |
      DRM render-node ioctl
            |
  kernel validation, per-file ownership,
  mappings, cache management and scheduling
            |
       MSVDX + MTX firmware
            |
   completion IRQ -> job fence
            |
        NV12 output
       /           \
reference readback   DMA-BUF export -> compositor/KMS
                                         |
                                     Overlay2
                                         |
                        independently proven retirement
```

The decoder is a producer; display is a separate consumer. Neither a userspace handle close nor a successful ioctl proves that all hardware accesses ended. The kernel owns resources until execution is known to have stopped, and display retains a reader lease until the fetch engine has actually retired the previous buffer.

## 5. Implementation milestones

### A. Device admission and non-destructive discovery

Identify the PCI device, revision, kernel module, firmware image and expected ABI. Probe capabilities read-only through a render node, using a distinct test-only gate during qualification. Reject a mismatched ABI rather than guessing compatibility. Preserve normal boot and display recovery. Record the firmware license and verify the image hash before any permitted load.

**Acceptance:** capability queries from an ordinary user; a disabled/unqualified device does not claim decode; unsupported hardware is rejected; no display disruption. Do not expose arbitrary MMIO or GPU addresses to unprivileged users.

### B. Kernel resource and job contract

Design a bounded, pointer-width-safe public ABI. Use fixed-width fields and explicit alignment, versioning, reserved fields, maximum sizes, plane offsets and typed access roles. Use GEM handles local to the DRM file. Import/export DMA-BUF only through documented lifetime rules.

Have the kernel copy and validate all request metadata, validate every resource and byte range, and translate addresses from known mappings. Reject arithmetic overflow, duplicate or conflicting access, out-of-range relocation locations, unknown flags, invalid slice ranges, and stale or cross-client handles. Pin the complete validated object set through completion. A command validator must understand accepted command formats; rejecting unknown formats is preferable to granting arbitrary registers or DMA access. Relocation is not an excuse to trust a user-provided address.

Use a per-job fence published only after a confirmed job admission; define definite failure versus ownership-unknown failure. Handle timeouts without unpinning memory still reachable by DMA. If stop/reset cannot be established, contain the engine and quarantine the buffers. Do not force module unload to recover from uncertainty.

**Acceptance:** compile ABI fixtures natively and on i386; exact struct offsets and ioctl numbers; negative tests with no submitted work; resource isolation; no premature free; bounded retention or safe device disable upon failure.

### C. Host/firmware protocol and command serialization

Establish the target firmware message envelope, ring ownership and completion status from licensed material and controlled observations. A successful interrupt is not sufficient: bind completion to the specific job/session and distinguish error status. Preserve ordering requirements for memory publication and cache visibility. Use explicit little-endian serialization rather than relying on C bitfield layouts.

Implement separate, narrowly testable encoders for:

1. Firmware render message and command-buffer envelope.
2. H.264 frontend entropy/picture/slice state.
3. Backend decode/reference/output state.
4. RENDEC and register-value write operations.
5. Bitstream DMA and bounded descriptor chains.
6. Required VLC initialization and public table data.

My [command ledger](COMMAND-PROVENANCE.md) marks verified public data and unresolved fields. For example, public PSB data reproduces 22 tagged VLC pairs and a 520-word table in two historical video binaries. That evidence does not validate the rest of a command stream. An independent implementer can start from the licensed source, reconstruct the public table, and create a test against exactly the known lengths and words, without receiving the OEM binaries.

**Acceptance:** golden encoding vectors derived from reviewed public facts; little-endian exact byte comparisons; bounded relocations; deliberately invalid commands rejected before hardware access; full provenance for every enabled opcode and field.

### D. Gallium Video and VA-API interface

Use Mesa's normal VA state tracker rather than introducing a private application API for every codec operation. Implement the screen's conservative video capability queries and video codec/buffer interface. Translate the VA/Gallium H.264 picture and slice parameters, references and supplied bitstream into typed, validated jobs; separate codec state from sample/storage objects.

Make buffer allocation and reuse independent of the codec. For NV12, record the actual luma/chroma offsets, row pitches, coded versus visible dimensions, allocation extent and modifier/layout. Do not simply assume the pitch equals the visible width. Account for coded padding and reference-picture lifetime. Synchronize reads/writes, decoder references, CPU maps and external users. Until safe async ownership is established, synchronous submission is a legitimate experimental baseline, but it is not a performance solution.

**Acceptance:** vainfo reports only the actually qualified profile/entry point; negotiated NV12 surfaces decode successfully; same code works without the experimental test harness; malformed slices and unsupported profile fields fail explicitly; caps are paired with matching kernel UAPI.

### E. Physical decoder qualification

Create small public or independently generated H.264 fixtures covering I and P frames with predictable output. Compare hardware NV12 output (including both chroma channels) to a reference decoder and compare PTS. Start at a small resolution, then exercise aligned and padded dimensions, 720p and other qualified modes.

One possible reproducible **reference** capture command (choose a fixture whose profile and bit depth match the decoder):

```sh
ffmpeg -v error -hwaccel none -i input.h264 -an -pix_fmt nv12 -f framehash -hash sha256 reference.framehash
```

For a correctly installed and qualified VA-API backend (replace the device path as appropriate):

```sh
vainfo --display drm --device /dev/dri/renderD128
ffmpeg -v verbose -hwaccel vaapi -hwaccel_device /dev/dri/renderD128 \
  -hwaccel_output_format vaapi -i input.h264 -an \
  -vf 'hwdownload,format=nv12' -f framehash -hash sha256 actual.framehash
```

These commands are illustrative, not evidence of an existing run. Use the same input and timing policy for both, inspect the FFmpeg decoder/device log and prove that VA-API was actually used. Framehash can include metadata and stream timebase differences; compare normalized PTS plus visible-plane hashes programmatically. Hardware download here is deliberate for validation; do not call this a zero-copy benchmark. Some valid codec outputs may differ by rounding; investigate and report differences, not silently discard them.

Record input SHA-256 and generating/encoding command, stream profile/features, exact boot ID, kernel/module/firmware/Mesa/DDI hashes, client UID, session and job IDs, fence result, complete output and reference hashes, elapsed time, errors and retained allocations. Preserve failing and passing logs.

Then test session reopen, two clients, invalid buffers, cancelled and failed jobs, deliberate fault containment in an isolated lab build, repeated streams, memory pressure, and graphics coexistence. Qualify multiple slices, CABAC, B pictures, weighting, Main/High or other profiles only after distinct correctness and lifetime tests. A draw/submit/IRQ/fence count is not decoded pixel proof.

### F. Export and zero-copy presentation

First qualify the NV12 decoder output and its producer fence. Then implement a DRM PRIME surface export contract for applications/compositors, including correct modifiers, plane metadata, file descriptor rights and synchronization. A surface reused for decoding while a consumer still reads it requires a separate allocation, a verified synchronization mechanism or an explicitly bounded wait.

Keep Overlay2 as a separate DRM/KMS implementation. Register a plane only with valid format/modifier, CRTC, clipping/scaling and atomic/legacy commit semantics. Track framebuffer ownership, GEM mappings, power and DMA resources until the hardware ceases fetching the old surface. A bank switch or latch may occur before the last read from the old buffer; do not infer retirement from latch alone. If retirement cannot be demonstrated, retain buffers within a bounded failure model and disable further reuse instead of accumulating an unbounded leak.

**Acceptance:** real decode → exported NV12 → display consumer; no CPU pixel copy in the intended zero-copy route; actual producer/consumer ordering; repeatable old-buffer retirement; sustained playback with A/V timing and no growing retained memory; safe disconnect, resolution change and recovery. Submit independent display work separately for review.

### G. Throughput and A/V timing

Measure before optimizing. Distinguish decode submission time, queue wait, GPU completion, producer fence, mapping, copy/conversion, consumer acquisition, vblank and actual presentation. Compare input PTS to the audio master clock; report dropped/late frames and fixed offset versus growing drift.

If one synchronous decode per frame limits throughput, consider a bounded asynchronous queue and per-surface fences. Establish reference ordering and maximum in-flight ownership before changing it. Do not hide a missed deadline with a larger timeout or change timestamps to mask drift. For Overlay2, prove safe DMA retirement before optimizing the number of surfaces. A decoder benchmark is not a measurement of browser playback or presentation.

## 6. Acceptance matrix and package

| Stage | Required evidence | Not enough |
| --- | --- | --- |
| ABI | Native/i386 layout, version/capability mismatch tests, matching kernel and userspace | Compile success |
| Encoders | Provenance ledger, public golden data, negative serialization cases | Similar-looking decompiled code |
| Decoder | Real hardware jobs, fences, visible NV12/PTS reference comparisons for each feature | C0 alone, host simulation |
| Isolation and recovery | Multiple clients, ownership and timeout tests, verified retained-resource policy | Process exit or a completed fence alone |
| Display | Actual NV12 consumption, producer/consumer sync, verified retirement and sustained playback | Latch or screenshot only |
| Upstream proposal | Reviewable source series, matching UAPI, exact source notices, accessible test evidence, explicit residual provenance uncertainties | A locally functional binary or a clean-room claim without records |

For the first proposed release, I would keep the userspace backend, kernel patch series, public ABI mirror, test vectors and scripts together, with a reproducible build recipe, exact commit identities and known limitations. I would not bundle OEM driver binaries or firmware without a verified redistribution basis. I would ship a video-only series with a real VA-API consumer demonstrating the kernel interface. If you later choose to submit your driver upstream, consult the [DRM upstream review requirements](https://docs.kernel.org/gpu/drm-uapi.html#open-source-userspace-requirements). Upstream submission is optional and independent of this handbook. I would keep unqualified display or 3D support outside the proposed advertised capability set.

## 7. What I would do differently from the historical Vitrail development

I would establish the provenance register and implementation boundary before coding. I would make the public licensed PSB corpus the primary source, keep hardware observation and implementation separate wherever restricted binary analysis is involved, keep independent implementation records, disclose AI assistance if used, and follow the applicable contribution policy if seeking upstream inclusion, and preserve all source and test lineage. I would never call a new driver clean-room merely because it has different names, architecture, or uses independently generated tests.

I would use the same stage gates for both Vitrail and a separate new driver. The purpose of an independent implementation is to provide reviewable evidence of a correct and legitimately sourced interface, not to conceal its research history.

## 8. Developer repository: detailed proposed tree

This is the repository I would create for an independent implementation. Names below are proposed design boundaries, not existing Vitrail files or upstream APIs. I would keep the first version compact and move these components into their Linux/Mesa destinations once the contracts are reviewable. The test program is not the production driver.

```text
msvdx-independent/
├── README.md
├── LICENSES/
│   ├── MIT.txt
│   └── GPL-2.0-only.txt
├── NOTICE.md
├── CONTRIBUTING.md
├── MAINTAINERS.md
├── docs/
│   ├── architecture/
│   │   ├── device-blocks.md
│   │   ├── host-firmware-protocol.md
│   │   ├── memory-and-addressing.md
│   │   ├── job-state-machine.md
│   │   ├── surface-layout.md
│   │   ├── fences-and-cache-coherence.md
│   │   └── display-retirement.md
│   ├── provenance/
│   │   ├── public-sources.tsv
│   │   ├── hardware-facts.tsv
│   │   ├── command-ledger.tsv
│   │   ├── source-exposure-declarations.md
│   │   ├── unresolved.md
│   │   └── review-decisions.md
│   ├── uapi/
│   │   ├── records.md
│   │   ├── capabilities.md
│   │   ├── errors.md
│   │   └── compatibility-matrix.md
│   └── validation/
│       ├── device-matrix.md
│       ├── feature-matrix.tsv
│       ├── recovery.md
│       └── reproducible-builds.md
├── linux/
│   ├── include/uapi/drm/msvdx_drm.h
│   └── drivers/gpu/drm/gma500/
│       ├── msvdx/
│       │   ├── Kbuild
│       │   ├── device.c / device.h
│       │   ├── firmware.c / firmware.h
│       │   ├── power.c / power.h
│       │   ├── mmu.c / mmu.h
│       │   ├── bo.c / bo.h
│       │   ├── context.c / context.h
│       │   ├── uapi.c / uapi.h
│       │   ├── validate.c / validate.h
│       │   ├── validate_h264.c / validate_h264.h
│       │   ├── relocate.c / relocate.h
│       │   ├── message.c / message.h
│       │   ├── ring.c / ring.h
│       │   ├── job.c / job.h
│       │   ├── fence.c / fence.h
│       │   ├── irq.c / irq.h
│       │   ├── recovery.c / recovery.h
│       │   ├── trace.c / trace.h
│       │   └── caps.c / caps.h
│       └── display/
│           ├── nv12_layout.c / nv12_layout.h
│           ├── overlay2_plane.c / overlay2_plane.h
│           ├── overlay2_commit.c / overlay2_commit.h
│           └── overlay2_retirement.c / overlay2_retirement.h
├── mesa/
│   ├── include/drm-uapi/msvdx_drm.h
│   └── src/gallium/drivers/msvdx/
│       ├── meson.build
│       ├── msvdx_screen.c / msvdx_screen.h
│       ├── msvdx_context.c / msvdx_context.h
│       ├── msvdx_video_caps.c / msvdx_video_caps.h
│       ├── msvdx_video_codec.c / msvdx_video_codec.h
│       ├── msvdx_video_buffer.c / msvdx_video_buffer.h
│       ├── msvdx_surface.c / msvdx_surface.h
│       ├── msvdx_prime.c / msvdx_prime.h
│       ├── msvdx_fence.c / msvdx_fence.h
│       ├── codec/
│       │   ├── h264_picture.c / h264_picture.h
│       │   ├── h264_slice.c / h264_slice.h
│       │   ├── h264_dpb.c / h264_dpb.h
│       │   ├── h264_bitstream.c / h264_bitstream.h
│       │   └── h264_check.c / h264_check.h
│       ├── encoder/
│       │   ├── bytes.c / bytes.h
│       │   ├── packet.c / packet.h
│       │   ├── h264_fe.c / h264_fe.h
│       │   ├── h264_be.c / h264_be.h
│       │   ├── h264_output.c / h264_output.h
│       │   ├── h264_references.c / h264_references.h
│       │   ├── h264_weights.c / h264_weights.h
│       │   ├── lldma.c / lldma.h
│       │   └── vlc_public.c / vlc_public.h
│       └── transport/
│           ├── drm.c / drm.h
│           ├── resources.c / resources.h
│           ├── relocations.c / relocations.h
│           ├── queue.c / queue.h
│           └── completion.c / completion.h
├── tests/
│   ├── meson.build
│   ├── abi/
│   │   ├── test_layout.c
│   │   ├── test_ioctl_numbers.c
│   │   └── test_header_mirror.sh
│   ├── encoder/
│   │   ├── test_public_vlc.c
│   │   ├── test_message.c
│   │   ├── test_frontend.c
│   │   ├── test_backend.c
│   │   ├── test_output.c
│   │   ├── test_references.c
│   │   ├── test_descriptor.c
│   │   └── test_relocations.c
│   ├── memory/
│   │   ├── test_nv12_layout.c
│   │   ├── test_buffer_ownership.c
│   │   ├── test_prime_lifetime.c
│   │   ├── test_fence_error.c
│   │   └── test_retirement.c
│   ├── negative/
│   │   ├── test_invalid_resource.c
│   │   ├── test_invalid_command.c
│   │   ├── test_bounds.c
│   │   ├── test_context_isolation.c
│   │   └── test_timeout_state.c
│   ├── physical/
│   │   ├── query_caps.c
│   │   ├── decode_one_frame.sh
│   │   ├── decode_reference_set.sh
│   │   ├── test_session_reopen.sh
│   │   ├── test_concurrent_clients.sh
│   │   ├── test_overlay_retirement.sh
│   │   └── test_av_sync.sh
│   └── vectors/
│       ├── README.md
│       ├── manifest.tsv
│       └── generate-baseline.sh
├── tools/
│   ├── configure-host.sh
│   ├── configure-i386.sh
│   ├── check-provenance.py
│   ├── check-abi.py
│   ├── compare-framehash.py
│   ├── compare-command-data.py
│   ├── collect-device-info.sh
│   ├── collect-kernel-trace.sh
│   ├── collect-run-manifest.sh
│   ├── summarize-latency.py
│   ├── check-buffers.py
│   └── package-evidence.sh
├── cross/
│   └── i686-bookworm.ini
└── ci/
    ├── host.sh
    ├── i386.sh
    └── qemu-user.sh
```

I would keep the driver patch series and development notes separate from large upstream source snapshots unless a standalone fork is useful. The `linux/` and `mesa/` paths above represent the exact placement of a proposed series. Keep source changes in versioned branches or ordered patches against pinned upstream revisions. Do not create a second public ABI merely to make this illustrative layout match existing Vitrail.

### File-level contracts

| File group | Inputs | Outputs / responsibility | Invariant |
| --- | --- | --- | --- |
| `device`, `caps`, `power`, `firmware` | Known PCI match, permitted firmware, checked initialization | Capability state, controlled power ownership | No capability advertisement until positively qualified |
| `context`, `bo`, `mmu` | DRM file, GEM handles, resource metadata | Private context key and pinned mappings | No access across unrelated clients; no arbitrary DMA address supplied by user |
| `uapi`, `validate`, `validate_h264`, `relocate` | Bounded copy of submission metadata and encoded commands | Validated job with kernel-owned relocations | Unknown opcode/role, overflow or unsupported stream form fails before issue |
| `message`, `ring`, `job`, `irq`, `fence` | Validated job, known firmware protocol | Single owned request and correlated completion | No double publication, stale completion, premature resource release or ambiguous success |
| `recovery` | Failure/timeout, proof of stop or lack thereof | Recovered or contained engine | No mapping reuse merely because a deadline expired |
| `video_caps`, `video_codec`, `video_buffer` | Gallium Video requests and picture descriptors | Codec lifecycle and NV12 resources | Only qualified capabilities; no hidden software decode presented as hardware |
| `h264_picture/slice/dpb/bitstream/check` | Valid codec state from the frontend | Normalized, bounded picture/slice/reference records | Exact profile constraints, reference indices, sizes and ownership |
| `encoder/*` | Normalized state and proven field contracts | Deterministic LE byte streams and declared relocation slots | Every field traceable; no embedded physical addresses |
| `transport/*` | Encoded job, resource/fence references | Checked ioctl request and completion | ABI matching; failures propagate without freeing a potentially live job |
| `surface`, `prime`, `fence` | GEM video surfaces and producer/consumer state | Correct plane/export metadata and synchronization | Allocation generation and retirement are tracked independently of VA surface ID |
| `display/*` | Validated framebuffer and plane request | KMS/display ownership and retirement | Latch is not DMA-stop; retain old reader ownership until independently qualified |

## 9. Tools: what to install, why and what to record

| Tool | Use |
| --- | --- |
| Git, git-format-patch, git-am, git-bundle | Pin source; create small reviewable commits; preserve source lineage and reproducible series. |
| GCC/Clang, binutils, pkg-config, Meson, Ninja | Build native host fixtures and cross-compile i386 Mesa. Use the toolchain matching the target userspace. |
| Debian `gcc-i686-linux-gnu`, `g++-i686-linux-gnu`, cross libc development headers | Build ELF32 i386 on an x86-64 or ARM64 workstation; set the correct target sysroot. |
| `readelf`, `file`, `objdump`, `nm` | Inspect **our own** artifacts for ELF class, machine, dependencies, build IDs, symbols and ABI; not a license to import proprietary routines. |
| `qemu-i386` (qemu-user) | Run own i386 ABI/encoder fixtures against the target libc without a Mini. |
| ASan, UBSan, compiler warnings | Exercise bounds, arithmetic, object lifetimes and undefined behavior offline. Fuzz validators with only legal synthetic fixtures, never uncontrolled hardware commands. |
| Linux kernel headers, kbuild, modinfo | Build exact module for matching kernel configuration; inspect vermagic and module metadata. |
| libdrm, libva, vainfo, FFmpeg | Normal DRM/VA-API path, capability queries, decode and independent frame comparison. |
| ffprobe, ffmpeg framehash | Determine exact codec profile, reference inputs, timebase and output PTS/hash. |
| trace-cmd/ftrace, perf, strace, dmesg | Capture our driver's latency, submission, fence, IRQ, error and ownership behavior (privileged kernel instrumentation only in an isolated lab). |
| modetest, drm_info | Inspect KMS connector/plane/format and DRM caps; avoid changing the active display while inspecting. |
| Python 3, sha256sum, tar, diff, cmp | Deterministic evidence packaging, file/byte comparisons, resource accounting and manifests. |
| Optional Ghidra / other decompiler | Only in a separately controlled research role if legally permitted. Do not expose the independent implementer to restricted binaries/disassembly. Use public-source reconstructions whenever possible. |

Example Debian/Ubuntu development setup for a workstation (package names vary by release; this is not an installation command for the Mini):

```sh
sudo apt update
sudo apt install git build-essential clang lld meson ninja-build pkg-config \
  python3 python3-mako python3-ply bison flex \
  gcc-i686-linux-gnu g++-i686-linux-gnu libc6-dev-i386-cross \
  binutils-i686-linux-gnu qemu-user libdrm-dev libva-dev \
  ffmpeg vainfo strace trace-cmd
```

Install additional Mesa dependencies for the pinned branch and target platform via the distribution's Mesa source build dependencies or [Mesa's build documentation](https://docs.mesa3d.org/meson.html). Do not mix host libdrm/libva with the target i386 libraries. Use a distinct i386 sysroot containing matching development headers, libraries and pkg-config metadata, prepared from an appropriate distribution archive. Do not install the experimental driver over the stable Mini installation merely to test a build.

### Cross-file example

For a Debian i386 sysroot identified by `/opt/msvdx-sysroot-i386`, I would use a Meson cross file along these lines, adjusting actual compiler and library paths to the sysroot:

```ini
[binaries]
c = ['i686-linux-gnu-gcc', '--sysroot=/opt/msvdx-sysroot-i386']
cpp = ['i686-linux-gnu-g++', '--sysroot=/opt/msvdx-sysroot-i386']
ar = 'i686-linux-gnu-ar'
strip = 'i686-linux-gnu-strip'
pkg-config = 'pkg-config'
exe_wrapper = ['qemu-i386', '-L', '/opt/msvdx-sysroot-i386']

[host_machine]
system = 'linux'
cpu_family = 'x86'
cpu = 'i686'
endian = 'little'

[properties]
sys_root = '/opt/msvdx-sysroot-i386'
pkg_config_libdir = [
  '/opt/msvdx-sysroot-i386/usr/lib/i386-linux-gnu/pkgconfig',
  '/opt/msvdx-sysroot-i386/usr/share/pkgconfig',
]
needs_exe_wrapper = true
```

The cross file is a template, not a tested configuration for every host. Verify the compiler's search paths, multiarch layout and target interpreter. On the Mini's Atom, avoid accidentally compiling for newer x86 SIMD instructions. Use target-compatible flags and verify the actual ELF dependencies.

## 10. Build workflow with isolation and evidence

### A. Establish source versions

```sh
git status --short
git rev-parse HEAD
git diff --binary > working-tree.patch
git log -1 --format=fuller
```

For a paired proposal, record Linux base, Mesa base, both branch tips, applied patch hashes, source-license manifest, firmware identity and target compiler information. Keep the complete work tree (including uncommitted files) in a versioned backup. Prefer one patch per contract or feature; independently review the public UAPI before admitting any job.

### B. Build and run portable fixtures

The following commands assume the proposed test project has been implemented with a Meson build; they will not work against the published review slice as-is.

```sh
meson setup build-host tests -Dbuildtype=debug \
  -Db_sanitize=address,undefined -Dwerror=true
ninja -C build-host
meson test -C build-host --print-errorlogs

meson setup build-i386 tests --cross-file cross/i686-bookworm.ini \
  -Dbuildtype=debug -Dwerror=true
ninja -C build-i386
meson test -C build-i386 --print-errorlogs
file build-i386/abi/test_layout
readelf -h build-i386/abi/test_layout
```

Where ASan support or QEMU user compatibility is unavailable, run sanitizers natively and the ABI/control tests in i386 separately. The public UAPI header mirror should compare byte-for-byte with the corresponding Linux header.

### C. Build paired userspace and kernel

For an integrated experimental Mesa branch, inspect that pinned version's `meson_options.txt` and its driver-registration code first. A driver name becomes selectable only after its Meson wiring and capabilities exist. Do not claim that stock upstream Mesa already has an MSVDX driver option.

```sh
# Replace MESA_DRIVER with the name registered in your experimental branch.
MESA_DRIVER=msvdx
meson setup build-mesa-i386 mesa \
  --cross-file cross/i686-bookworm.ini \
  -Dprefix=/usr -Dbuildtype=release \
  -Dgallium-drivers="$MESA_DRIVER" -Dvulkan-drivers='' \
  -Dgallium-va=enabled -Dplatforms=x11,wayland
ninja -C build-mesa-i386
DESTDIR="$PWD/staging-mesa" meson install -C build-mesa-i386
```

Mesa option names vary across versions: inspect `meson configure` and the selected branch rather than blindly applying this template. A video-only screen may require additional loader integration. Compile for the target distro's libc/libdrm/libva, and verify `file` and `readelf -d` on the staged DDI. A successful staged build does not qualify it on hardware.

For an out-of-tree **development** kernel module against exact configured target headers:

```sh
make -C "$KERNEL_BUILD" M="$MODULE_SOURCE" ARCH=x86 \
  CROSS_COMPILE=i686-linux-gnu- modules
modinfo "$MODULE_SOURCE/remesa_gma500gfx.ko"
readelf -n "$MODULE_SOURCE/remesa_gma500gfx.ko"
sha256sum "$MODULE_SOURCE/remesa_gma500gfx.ko"
```

Use the actual module name produced by your build; `remesa_gma500gfx` is the historical Vitrail test name, not a required new driver name. For an in-tree proposal use normal kernel kbuild in a configured source tree. Verify exact target kernel version, configuration, vermagic and symbols, and retain a known-good recovery boot. A kernel module compiled for a different ABI cannot be safely assumed compatible.

### D. Test on the actual target

Read-only baseline before installing or loading any experimental module:

```sh
uname -a
lspci -nnk
cat /proc/sys/kernel/random/boot_id
ls -l /dev/dri
modinfo gma500_gfx
vainfo --display drm --device /dev/dri/renderD128
```

Only proceed to a narrowly qualified, reversible hardware test once the exact paired build has passed checks and the target operator has authorised the experiment. Do not force-unload the active display driver or disable validators. Keep the stock boot available, one hardware executor at a time, and a bounded test duration. Record the full run with both reference and actual framehash outputs. For a physical negative test, use a purpose-built admission or fault-containment fixture rather than arbitrary register writes.

## 11. Minimal reproducibility schemas

For the provenance register, I would use a tab-separated record like:

```text
fact_id   unit   field_or_opcode   value_or_rule   source_kind   source_commit   file_and_symbol   license   evidence_id   confidence   reviewer   implementation_commit
VLC001    VLC    table_word_order  see_public_table public_code b89bcc9...      psb_H264.c         MIT       VLC-CROSSCHECK exact        pending    <commit>
MSG001    MTX    message_ID        unresolved      unresolved  -               -                  -         -              unknown      pending    -
```

The examples are intentionally incomplete; a real record uses the full source revision, qualified symbol, hash and reviewer. For a physical test manifest:

```text
run_id, utc_time, device_pci_id, revision, boot_id, kernel_release,
kernel_build_id, module_sha256, firmware_sha256, mesa_commit, ddi_sha256,
uapi_version, input_sha256, input_profile, frame_count, reference_hashes,
actual_hashes, pts_result, completion_count, errors, pool_bytes_before,
pool_bytes_after, dma_retirement_status, elapsed_ms, result
```

Keep raw output, not just a summary row. Include the device and feature matrix so a later profile never retroactively changes an earlier test's meaning. Where full logs or source cannot be published, explicitly label them as private but retained evidence, and provide a public reproducible substitute where permitted.

### Suggested initial qualification order

1. Public source and license inventory.
2. ABI layout and capabilities; no hardware execution.
3. Command writer fixtures and validator negatives.
4. Physical one-I-frame NV12 comparison.
5. I/P reference-picture sequence and repeated sessions.
6. Long decode with stable ownership, framehash/PTS and negative recovery tests.
7. VA-API application interoperability.
8. DMA-BUF export with exact per-plane metadata and consumer synchronization.
9. Overlay2 KMS/display qualification including retirement.
10. Throughput and A/V playback quantification.
11. Expand profile/stream feature coverage and publish reproducible results. Upstream review is optional.

I would not combine this sequence with SGX shader compilation, Vulkan, or browser graphics qualification. The decoder and its public interface can be reviewed on their own.


---

## 12. Hardware map and glossary

**Note ID:** HW-000 · **Tags:** #hardware #poulsbo #msvdx

Before writing commands, I distinguish the host CPU, the decoder, and the display controller. In Poulsbo, Intel GMA 500 is a platform identity, not a single instruction set. Do not infer MSVDX commands from SGX 3D shaders.

| Term | What to learn | Typical mistake |
| --- | --- | --- |
| PCI function | Device ID, revision, BARs and interrupt routing | Assuming another SoC with MSVDX has the same registers |
| MMIO | Host access to hardware registers | Treating every offset as safe to write |
| MTX | Embedded controller running decoder firmware | Assuming the host can submit arbitrary MTX code as a video job |
| VEC / entropy processing | Decoder front/back-end roles, bitstream state and codec control | Confusing encoded bitstream bytes with command-buffer bytes |
| RENDEC | Register/decoder state-related command or context machinery; exact protocol is generation-specific | Copying field layouts from a different firmware without checking them |
| LLDMA | Linked DMA descriptor mechanism | Assuming a descriptor is a raw host pointer |
| GEM BO | Kernel-managed buffer object | Confusing a local GEM handle with a global address |
| MMU/GTT | Hardware-address mapping and aperture | Passing userspace virtual addresses to the engine |
| DPB | Decoded picture buffer; reference and reorder state | Treating every decoded picture as immediately presentable |
| NV12 | 4:2:0 video layout with luma and interleaved chroma | Using visible width for row pitch without checking |
| Fence | Completion/dependency object | Treating fence error as proof that DMA has stopped |
| PRIME / DMA-BUF | Inter-process and cross-driver shared-buffer transport | Assuming sharing implies no copying or synchronization |
| KMS / Overlay2 | Display presentation and plane access | Confusing a register latch with retirement |

> [!WARNING]
> Hardware blocks, firmware versions, addresses, command IDs and capability limits are separate contracts. I treat any unverified correspondence as a hypothesis. I do not take a register name from a header and automatically admit it through a kernel validator.

**Related notes:** [Firmware](#15-firmware-protocol-and-command-encoder-notes), [Resource roles](#14-kernel-job-and-resource-notes), [Display](#19-prime-display-and-av-sync-notes).

## 13. Research notebook: how I turn a hardware observation into a driver feature

**Note ID:** RE-100 · **Tags:** #provenance #research #workflow

I recommend creating one note per hardware contract before writing production code. A useful observation is not yet an implementation. I keep an explicit trail from the source to the hypothesis to the test to the commit.

### Example note template

```yaml
---
id: HW-EXAMPLE-001
title: Decoder register write record
tags: [hardware, encoder, hypothesis]
device: "8086:8108"
firmware: "exact hash required"
status: unresolved
source_kind: public-source
source_revision: "full commit SHA"
source_file: "path to original licensed source"
reviewer: pending
implementation_commit: null
---
```

Each note should contain:

- **Question:** What is the behavior I need to implement?
- **Scope:** Device, firmware, kernel, userspace ABI and permitted source.
- **Observation:** Raw bytes or trace excerpt from an authorized source, including context and limitations.
- **Hypothesis:** What the field or operation might mean.
- **Discriminator:** A bounded, independent test that would distinguish competing interpretations.
- **Expected and actual:** Results including reference comparison, not just a success return.
- **Conclusion:** Confirmed, partially supported, refuted, or unresolved.
- **Links:** Other contracts on which this one depends, plus implementing and testing commits.
- **Restrictions:** What must still remain disabled.

> [!TIP]
> Use plain Markdown links so they work both in GitHub and Obsidian. In Obsidian you may additionally create private backlinks and local aliases. Keep public artifacts free of proprietary dumps, private paths, credentials or unpublished firmware.

### Evidence levels

| Level | Meaning | May I claim hardware support? |
| --- | --- | --- |
| E0 | Assumption, unconfirmed source or reverse-engineering hypothesis | No |
| E1 | Public licensed source correspondence for the identified generation or exact data | No |
| E2 | Deterministic host serialization/validation fixture passed | No |
| E3 | Same fixture passed on i386, including the real ABI layout | No |
| E4 | Controlled physical job completed, matched to the correct fence | Only execution/completion observed |
| E5 | Physical pixels and timestamps agree independently for the named stream | Qualified for that tested scope |
| E6 | Repeated profiles, session isolation, timeout/recovery and memory lifetime pass | Qualified for the tested matrix |
| E7 | Independent applications and long-running presentation pass | Usable within documented limits |

For legal provenance, maintain a separate source status. E7 does not magically turn an unknown origin into licensed code.

## 14. Kernel job and resource notes

**Note ID:** KRN-200 · **Tags:** #kernel #gem #mmu #fence

I start with a single in-flight decode job. I use a central job object with explicit ownership transitions. It captures every reference needed for decoding before admission, and owns the completion fence until a definite outcome. Below is a conceptual state machine, not a description of MTX firmware internals.

```mermaid
stateDiagram-v2
  [*] --> Constructed
  Constructed --> Validated: verify immutable request
  Constructed --> Rejected: invalid request
  Validated --> Reserved: acquire resource ownership
  Reserved --> Rejected: admission fails before issue
  Reserved --> Issued: publish to device
  Issued --> Completed: matching valid completion
  Issued --> Failed: known error completion
  Issued --> Uncertain: lost or ambiguous completion
  Completed --> Retired: hardware access ended
  Failed --> Retired: stopped access proven
  Failed --> Quarantined: cannot prove access stopped
  Uncertain --> Quarantined
  Quarantined --> Retired: independently verified stop
  Retired --> [*]
  Rejected --> [*]
```

### Resource taxonomy

| Role | Direction | Owner during execution |
| --- | --- | --- |
| Input bitstream | Decoder reads | Job; application cannot replace its active bytes |
| Command BO | Firmware/engine reads | Job; immutable after validation, kernel patches only approved slots |
| Reconstructed NV12 | Decoder writes | Producer job; external consumers wait for success |
| Reference pictures | Decoder reads | Active decode job and DPB |
| Colocated/reference state | Profile-specific | Internal driver object with verified extent |
| VLC or probability table | Decoder reads | Driver-owned initialized immutable table |
| DMA descriptors / context state | Firmware-defined | Job/internal allocation; no arbitrary addresses |
| Display scanout reader | Display reads | Display plane until proven retirement |

I use immutable snapshots or checked lifetimes, not a userspace promise that the bytes will remain untouched. The validated resource set, address ranges, CPU/device access directions, mappings, and actual command spans must agree.

### Validation order

1. Validate ioctl version, size, flags and reserved fields.
2. Bound all counts before allocation or multiplication. Copy the userspace records into kernel-owned storage.
3. Resolve handles under the correct DRM file; check roles, sizes, plane offsets, ranges and duplicate/conflicting usage.
4. Acquire necessary reservation locks and dependencies. Treat shared readers and exclusive writers according to the selected kernel's documented `dma_resv` rules.
5. Validate the complete immutable command stream: recognized opcode, length, allowed fields, placement and reference slots.
6. Pin/map the exact authorized object ranges. Apply checked relocations without permitting user-selected physical addresses.
7. Publish job identity and fence with no ambiguous lifetime transition.
8. Observe correlated completion or contain an uncertain outcome; release resources only under the established retirement rule.

The [Linux DMA-BUF documentation](https://docs.kernel.org/driver-api/dma-buf.html) describes the reservation/fence model, and [sync_file](https://docs.kernel.org/driver-api/sync_file.html) describes explicit fence FD transport. Check the documentation for the kernel version you build. Error paths are part of the interface, not an afterthought.

### Unit tests before a hardware run

| Test | Expected result |
| --- | --- |
| Count or byte-size overflow | Refused before allocation |
| Invalid or foreign handle | Refused before mapping/issue |
| Resource with insufficient range | Refused; no hardware submission |
| Overlapping read/write roles without supported semantics | Refused |
| Unknown opcode/flag or nonzero reserved field | Refused |
| Relocation outside known field | Refused |
| Context destroyed with active work | References retained until a proven terminal outcome |
| Duplicate, stale, or mismatched completion | Never treated as the current job's success |
| Timeout with unknown DMA state | No unsafe reuse; contained failure |

### Inspecting a development target without writing registers

I use read-only inventories first (commands are examples, not a promise that every system exposes the same paths):

```sh
lspci -nnk
uname -r
ls -l /dev/dri
modinfo gma500_gfx
cat /proc/sys/kernel/random/boot_id
cat /proc/interrupts
dmesg | grep -iE 'drm|gma500|msvdx|firmware'
```

Avoid reading or writing arbitrary MMIO through `/dev/mem`; build scoped, reviewable driver diagnostics for your own test kernel. Keep logs bounded and avoid exposing unrelated processes' memory or credentials.

## 15. Firmware protocol and command encoder notes

**Note ID:** CMD-300 · **Tags:** #firmware #mtx #rendec #encoder

The firmware is a distinct executable and ABI. Pin the image's version, size and SHA-256, record its licensing basis, and separately record the exact hardware revision and firmware protocol used. I never assume that every firmware sharing a name uses the same transport.

> [!IMPORTANT]
> In Vitrail's historical development, I obtained the RENDEC encoding from analysis of the MSVDX firmware. The public PSB code also contains RENDEC-related operations, but I do not claim that those public routines were the original source of my exact encoding. I have not yet pinned the specific firmware image and instruction offsets for that derivation in the public ledger. An independent developer should reconstruct the relevant contract from acceptable sources and controlled observations instead of treating my experimental encoding as provenance-cleared. See [COMMAND-PROVENANCE.md](COMMAND-PROVENANCE.md).

### Command families: separate the encoder from the state

| Layer | Example responsibilities | What to record |
| --- | --- | --- |
| Host message wrapper | Job ID, size, context, flags, command-buffer location and completion association | Envelope revision; field widths and validation |
| Slice control and input | Checked bitstream extent and slice control metadata | Slice/byte/bit units and alignment |
| Frontend state | Profile, picture and slice controls | Register locations and bitfields under test |
| Backend state | Reconstruction, references, weights, output controls | Reference-list and surface semantics |
| Sequential/register-pair state records | RENDEC or equivalent verified encodings | Exact words, length formula, permitted register ranges |
| VLC | Publicly licensed codebook and associated register/value data | Source revision, license notice and byte-for-byte tests |
| LLDMA | Bound descriptor chain and approved addresses | Verified field units, termination and maximum length |
| Relocations | Symbolic references to known resources | Role, source index, offset and checked range |

Separate three byte streams in your logs: the video bitstream, the generated command records, and the firmware transport envelope. Separately record relocations before and after binding. Avoid exporting physical addresses or raw kernel memory in published logs.

### Encoder design pattern (conceptual pseudocode)

```text
normalize_picture(verified_profile, api_picture, api_slice)
    -> checked_picture_state OR explicit_unsupported

encode_picture(checked_picture_state, qualified_field_contracts)
    -> immutable_command_bytes + typed_relocation_requests
    OR explicit_error

validate_and_bind(immutable_command_bytes, typed_relocations, owner_resources)
    -> validated_kernel_job OR pre_issue_error
```

Use fixed-width types, explicit little-endian encoding, capacity-before-write checks and a staging buffer. On failure, leave the old destination untouched. A fixture can deliberately test every length boundary without touching hardware.

Do not publish raw firmware or its disassembly without permission. The reviewable artifacts are verified facts, licensed reference source, independently implemented encoders, synthetic fixtures, and evidence of their execution.

## 16. Video codec and surface notes

**Note ID:** VID-400 · **Tags:** #h264 #nv12 #gallium #vaapi

I would begin with one fully supported H.264 subset rather than an advertised decoder that refuses arbitrary parts of a stream.

### Implement an API-to-job boundary

```mermaid
sequenceDiagram
  participant A as Application
  participant V as VA frontend
  participant C as Gallium codec
  participant D as DRM kernel
  participant H as MSVDX
  A->>V: Picture and slice data
  V->>C: Normalized API picture / bitstream
  C->>C: Check profile and references
  C->>D: Typed resources and encoded request
  D->>D: Validate, map, relocate
  D->>H: Issue qualifying job
  H-->>D: Correlated completion status
  D-->>C: Completion fence / error
  C-->>V: Completed surface or error
  V-->>A: Surface available after synchronization
```

The API picture parameters, slice data and DPB management must describe the same picture. Decode order and presentation order can differ. I would test the simplest Baseline I-frame first; then P-frame references, crop and padding; then consider other profiles only after independent qualification. A missing reference is an error, not a request to substitute a blank surface.

### NV12 layout: worked example, not Poulsbo register values

For a hypothetical **linear, tightly packed** 1280×720 NV12 allocation with both pitches equal to 1280 bytes, the luma extent is 921,600 bytes and the interleaved chroma extent is 460,800 bytes. Total: 1,382,400 bytes before additional alignment or padding.

```text
plane 0 (Y):  offset 0       pitch 1280  rows 720
plane 1 (UV): offset 921600  pitch 1280  rows 360
total bytes: 1382400
```

Real hardware allocations may use larger pitches, padded dimensions or different offsets/layouts. I track them explicitly; I do not derive a GPU plane address from visible size unless the layout contract proves that formula. Test plane padding, allocation bounds, crop, nonuniform luma and distinguishable chroma patterns. Incorrect U/V order can produce a plausible-looking but wrong frame.

### Surface generation and references

A VA surface ID is an API identifier. It may represent different allocations across generations. Keep a buffer generation, its producer fence, reference ownership and pending external readers independently. When a surface must be recycled, choose only storage that is no longer accessed by any decoder or display consumer.

Useful invariants: decode result belongs to the submitted generation; a failed job never produces a successful image; pending references preserve decoder state; display retains its own lease; CPU readback waits for a successful producer and uses the actual plane pitch.

## 17. Validation laboratory

**Note ID:** QA-500 · **Tags:** #testing #physical #framehash

Create a reproducible corpus from synthetic or otherwise redistributable media. For example, when FFmpeg includes libx264, the following is an illustrative generator for a tiny progressive H.264 constrained-baseline-oriented stream with no B pictures or CABAC; inspect the resulting stream rather than relying on command-line intent:

```sh
ffmpeg -f lavfi -i testsrc2=size=320x240:rate=30 -t 4 \
  -pix_fmt yuv420p -c:v libx264 -profile:v baseline \
  -x264-params "cabac=0:bframes=0:slices=1:keyint=30:min-keyint=30:scenecut=0" \
  -f h264 baseline-320x240.h264
ffprobe -v error -show_streams baseline-320x240.h264
sha256sum baseline-320x240.h264
```

Check the encoder's actual SPS/PPS and slice count; FFprobe stream metadata alone does not prove every per-picture constraint. Use an independently licensed reference decoder. Compare NV12 bytes and presentation order; the raw elementary stream may not contain container PTS, so a separate timestamped fixture is needed to test real PTS behavior.

Use the reference and VA-API framehash commands in [physical decoder qualification](#e-physical-decoder-qualification).

| Stage | Representative fixtures | Evidence |
| --- | --- | --- |
| T00 | ABI and encoder host vectors | Exact bytes, guard regions, refused negatives |
| T01 | Same under i386/QEMU | Target ABI; not video hardware |
| T02 | One I picture, distinct chroma | Corresponding fence plus NV12 exact comparison |
| T03 | One I followed by P pictures | Reference lifetime and reconstruction |
| T04 | Padded/cropped dimensions | Correct plane layout and visible extent |
| T05 | Long sequence | Per-frame hashes, PTS, job identity, memory accounting |
| T06 | Close/reopen + concurrent clients | Isolation, allocation generation, no leaked ownership |
| T07 | Expected refused request | No submission; correct error |
| T08 | Controlled timeout laboratory | Error publication, retained ownership, known recovery state |
| T09 | PRIME export | Plane offsets/pitches/modifier, producer/consumer synchronization |
| T10 | Display retirement | Old buffer no longer fetched before reuse, continuous playback |

Each run must be tied to exact source/build identity. Keep failures alongside successes. I measure time separately from correctness: a reference readback is useful for pixel verification but adds overhead and should not be reported as zero-copy performance.

## 18. Debugging map

**Note ID:** DBG-600 · **Tags:** #debug #trace #failure

```mermaid
flowchart TD
  A[Application failure] --> B{VA backend recognized?}
  B -- No --> C[DDI loading and ABI caps]
  B -- Yes --> D{Request admitted?}
  D -- No --> E[Validation, owner, resources, profile]
  D -- Yes --> F{Hardware completion correlated?}
  F -- No --> G[Transport, IRQ, timeout containment]
  F -- Yes --> H{NV12 matches reference?}
  H -- No --> I[Commands, references, layout, synchronization]
  H -- Yes --> J{Display correct?}
  J -- No --> K[Export, compositor, KMS, retirement]
  J -- Yes --> L[Measure latency and stability]
```

| Symptom | First evidence I would collect | What not to assume |
| --- | --- | --- |
| `vainfo` cannot initialize | libva logs, actual loaded DDI, PCI ID, UAPI version/caps | Driver filename alone proves compatibility |
| `EINVAL` / `ENOTSUP` before issue | Exact validation reason, profile, flags and bounds | Hardware execution failed |
| `EBUSY` | Active owner, reservations, map and fence state | Lowering safety checks fixes the owner contract |
| Fence timeout | Job ID, firmware ring state, interrupt logs, last verified ownership | Buffer can be freed just because time expired |
| Completed but incorrect chroma | NV12 plane metadata, UV order, reference hashes, pitch | Display is necessarily at fault |
| Correct NV12 but black window | PRIME export metadata, producer fence, plane/display state | Decoder command generator must be rewritten |
| A/V drift | Input timebase, audio master clock, dropped/late frames, queue timing | Fixed audio offset fixes throughput |
| Increasing RAM use | BO counts by role, live refs, fences, quarantine bytes, external leases | All retained buffers are leaks; retention after uncertain DMA is intentional |

Suggested diagnostic artifacts: `caps.json`, `abi.txt`, sanitized command/relocation manifests, input and output hashes, timing events, `kernel.log`, reference decoder logs, and `README.md`. Keep the raw data private until the source/license and sensitive-data review is complete.

## 19. PRIME, display and A/V sync notes

**Note ID:** DSP-700 · **Tags:** #dma-buf #overlay2 #kms #latency

```mermaid
flowchart LR
  A[Decode writer] -->|producer fence| B[NV12 GEM buffer]
  B -->|DMA-BUF descriptor| C[Display consumer]
  C --> D[Overlay plane latch]
  D --> E[Independently proven fetch retirement]
  E --> F[Buffer reusable]
```

I record **three independent conditions** for an old surface: the decode writer finished, every other reader finished, and display is confirmed no longer reading that allocation. An observed latch establishes neither the last condition nor successful sustained playback.

In a simple two-surface experiment, buffer A may be scanned out while the decoder writes B. When B becomes the display source, A can only return to the reusable pool after its display ownership ends under a qualified rule. If DMA retirement is unknown, retain A and stop before resource exhaustion; do not silently use it again.

For NV12 export I check: one or more objects as required by the actual layout, each plane's object index, offset and pitch, format, modifier, access rights, producer fence, generation and consumer lifetime. DMA-BUF export alone is not proof of no CPU copies in the full application path.

### Timing event schema

```text
job_id, picture_id, surface_generation, pts,
queued_ns, submit_ns, issued_ns, completion_ns, fence_ns,
export_ns, consumer_acquire_ns, present_ns, old_retire_ns,
audio_clock_ns, dropped, error
```

Use a monotonic clock for durations and a correctly converted stream timebase for PTS. Don't subtract wall-clock time from PTS without a common origin. Inspect p50/p95 and worst-case for each stage instead of conflating decode and presentation. For example, the time inside an ioctl may include waiting, validation, mapping and hardware processing: it cannot be equated to engine execution without further instrumentation.

## 20. First release checklist

**Note ID:** REL-800 · **Tags:** #release #packaging

I would ship a small, honest decoder that people can use with a documented target environment. It does not need a completed 3D driver or an upstream merge.

- [ ] Repository has a license inventory, notice file, provenance ledger and source/build pins.
- [ ] Target hardware, exact kernel and firmware compatibility matrix, verified runtime limits.
- [ ] Host and i386 tests pass; fixtures and commands can be reproduced offline.
- [ ] Physical single-frame, reference sequence and long-run correctness evidence attached.
- [ ] Client isolation and fault containment tested; no unknown DMA reuse.
- [ ] Install instructions distinguish staging/test and deployment; reversible package and known-good recovery boot.
- [ ] VA frontend detects correct driver; unsupported features are refused and not advertised.
- [ ] PRIME/Overlay2 only advertised if its own validation and retirement evidence passes.
- [ ] Firmware redistribution permission is independently established or users are directed to a permitted acquisition route.
- [ ] Known problems, performance limits and how to submit a bug report are documented.

A useful bug report includes the device PCI identity, driver/kernel/DDI/firmware versions, exact input file or reproducible generated fixture, capability output, expected/actual framehash and relevant error trace. Never ask ordinary users to dump arbitrary device memory as a first diagnostic step.

## 21. How I maintain the notes

**Note ID:** DOC-900 · **Tags:** #obsidian #documentation

I use this handbook as a map of content. Each note is connected to its prerequisites, experiments, source and known limitations. If a register claim changes, update all notes that depend on it and link the commit establishing why. Do not silently overwrite the old experimental outcome.

A local vault can mirror the documentation structure in section 8:

```text
MSVDX-Vault/
  00 - Start Here.md
  01 - Hardware/
  02 - Public Sources/
  03 - Firmware and Commands/
  04 - DRM and Memory/
  05 - Codec and Surfaces/
  06 - Tests and Physical Evidence/
  07 - Display and Performance/
  08 - Releases/
  99 - Unresolved/
```

The files and note IDs in this handbook are a suggested organization, not a claim that a separate vault has already been created. Open the Markdown file in Obsidian, where the front matter, callouts, internal heading links and Mermaid diagrams organize the material. The same document remains readable on GitHub. For private experimental notes, keep restricted material out of the public repository and the independent implementation corpus.

My goal is for another developer to be able to start at the hardware facts, build a small driver, reproduce each stage of validation, and know exactly what still needs investigation, regardless of whether the driver is ever submitted to Mesa.
