# Building an independent MSVDX driver for Poulsbo

**An implementation guide for developers of Vitrail-compatible backends**  
Draft for review, 23 December 2026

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

For upstream work these components should ultimately be integrated into the corresponding Linux DRM and Mesa source trees, not installed as conflicting parallel headers. Keep display and decode as different submissions and different validation series.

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

For the first proposed release, I would keep the userspace backend, kernel patch series, public ABI mirror, test vectors and scripts together, with a reproducible build recipe, exact commit identities and known limitations. I would not bundle OEM driver binaries or firmware without a verified redistribution basis. I would submit the video-only series with a real VA-API consumer demonstrating the kernel interface, respecting the [DRM upstream review requirements](https://docs.kernel.org/gpu/drm-uapi.html#open-source-userspace-requirements). I would keep unqualified display or 3D support outside the proposed advertised capability set.

## 7. What I would do differently from the historical Vitrail development

I would establish the provenance register and implementation boundary before coding. I would make the public licensed PSB corpus the primary source, keep hardware observation and implementation separate wherever restricted binary analysis is involved, avoid AI assistance for upstream-bound work until the maintainers clarify their policy, and preserve all source and test lineage. I would never call a new driver clean-room merely because it has different names, architecture, or uses independently generated tests.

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

I would not duplicate the whole Linux or Mesa repository into a second source project for review. The `linux/` and `mesa/` paths above represent the exact placement of a proposed series. Keep source changes in versioned branches or ordered patches against pinned upstream revisions. Do not create a second public ABI merely to make this illustrative layout match existing Vitrail.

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
11. Expand profile/stream feature coverage and solicit upstream review.

I would not combine this sequence with SGX shader compilation, Vulkan, or browser graphics qualification. The decoder and its public interface can be reviewed on their own.
