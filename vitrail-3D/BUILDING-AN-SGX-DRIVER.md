---
title: Building an independent PowerVR SGX535 graphics driver
aliases: [SGX535 Driver Handbook, Vitrail 3D Development]
tags: [vitrail, sgx535, ddk, gallium, nir, usse, pds, drm, dfd]
audience: independent-developers
status: architecture-and-development-guide
---

# Building an independent SGX535 3D driver

**A guide for developers who want to build their own graphics driver, with or without Vitrail.**  
23 December 2026. I wrote this for independent developers, students and hardware researchers, not as a Mesa merge proposal.

> [!IMPORTANT]
> The primary target I use is the PowerVR SGX535 revision 121 in Intel GMA 500/Poulsbo (PCI 8086:8108), on a Dell Inspiron Mini 12. SGX544 is not interchangeable with SGX535. A matching name or register offset is not enough to prove packet, firmware, memory or errata compatibility. This handbook is a proposed development path, not a claim that the public Vitrail repository provides a complete or conformant driver.

## Map of contents

- [Visual data-flow diagrams](../ARCHITECTURE-DFD.md) — full system, SGX3D runtime, native pipeline, DDK and research, video, 2D and presentation.
- [Hardware and source corpus](#1-hardware-and-source-corpus)
- [DDK design and research separation](#2-ddk-design-and-research-separation)
- [Development tree](#3-development-tree)
- [Linux DRM and UAPI](#4-linux-drm-and-uapi)
- [Mesa/Gallium frontend and resource state](#5-mesagallium-frontend-and-resource-state)
- [NIR, USSE, PDS and shader linking](#6-nir-usse-pds-and-shader-linking)
- [Native pipeline: TA, ISP and PBE](#7-native-pipeline-ta-isp-and-pbe)
- [2D, textures and presentation](#8-2d-textures-and-presentation)
- [Tools, build, and qualification](#9-tools-build-and-qualification)
- [Learning routes and diagnostics](#10-learning-routes-and-diagnostics)
- [Release gate](#11-release-gate)

## 1. Hardware and source corpus

**Note ID:** SGX-HW-100 · #hardware #provenance

| Block | Responsibility | Independently verify |
| --- | --- | --- |
| PCI, clocks and power | Device identity, accessible register windows, clock/reset dependencies | Board and revision, MMIO access, safe suspend/resume and recovery |
| MMU, GTT, GEM | Address translation and buffer lifetime | Aperture, alignment, permissions, context isolation, cache visibility |
| VDM | Vertex/geometry work dispatch | Correct draw state, indexing and input descriptors |
| USSE | Programmable shader execution | Instruction bits, precision, registers, termination and limitations |
| PDS | Data movement and shader-task dispatch | Vertex fetch, attribute placement, varying and sampler mapping |
| MTE | Primitive assembly/clipping setup | XYZW, winding, clipping, interpolation and orientation |
| TA | Tile/primitive preparation | Parameter memory and tile/list ownership |
| ISP | Visibility and depth/stencil | Depth functions, masks, culling and verified feedback |
| Texture sampling and fragment processing | Sampling and programmable fragment output | Formats, wrapping, filtering, mip/LOD, blending and discard |
| PBE / target store | Emit results to the correct render target | Packing, format, pitch, clipping and target ownership |
| 2D | Copies, fills and supported raster operations | Actual pixels, bounds and coexistence with 3D |
| Display / KMS | Scanout and plane ownership | Mode, framebuffer format, acquire/release and retirement |
| MSVDX | Separate video decoder | See the independent [MSVDX handbook](../vitrail_vc/BUILDING-AN-MSVDX-DRIVER.md) |

This is an architectural decomposition for learning. It is not a complete, verified register or instruction specification.

### Public and historical research references

I start with licensed files and official interface documentation:

- [Linux DRM GMA500 (v5.10)](https://github.com/torvalds/linux/tree/v5.10/drivers/gpu/drm/gma500), [DRM UAPI](https://docs.kernel.org/gpu/drm-uapi.html), [DRM KMS](https://docs.kernel.org/gpu/drm-kms.html) and [DMA-BUF](https://docs.kernel.org/driver-api/dma-buf.html).
- [Mesa 25.2.0 source baseline](https://gitlab.freedesktop.org/mesa/mesa/-/tree/mesa-25.2.0), [Gallium screen](https://docs.mesa3d.org/gallium/screen.html), [context](https://docs.mesa3d.org/gallium/context.html) and [NIR](https://docs.mesa3d.org/nir/index.html).
- [TI/Imagination SGX kernel DDK](https://git.ti.com/cgit/graphics/omap5-sgx-ddk-linux/). My existing provenance identifies historical recorded commits `cb46ba4d0c900f89f7ec0284f9803d476bfa98de` and `322bcda5f3076037e2e20ef9209f4f4d575a7d5f`, associated with a Poulsbo configuration and SGX535 headers. Check each actual revision, file and original notice before reuse.
- [Historical psb-kmp](https://github.com/gregkh/psb-kmp/tree/98b5307e5158a9ac401b29128ddd1184ae06b4d7) as a source of historical integration references. The [EMGD community mirror](https://github.com/EMGD-Community/intel-binaries-linux) is recorded in provenance as **unverified** and contains mixed notices.
- [TI user-mode DDK repository](https://git.ti.com/cgit/graphics/omap5-sgx-ddk-um-linux/) for identification of historical distributions, not a license to incorporate their binaries. Historical proprietary `psb_dri.so`, `Xpsb.so`, Cisco artifacts and the original Series5 SDK compiler are research exposures described in [PROVENANCE.md](../PROVENANCE.md). They are not redistributable source code or interchangeable runtime components.

I record each fact with a source revision, symbol, license, observed device and proof level. I do not infer a legal clean-room implementation from a passing test; for a genuinely separate implementation, use independent researchers and implementers wherever restricted binary analysis informed a contract.

## 2. DDK design and research separation

**Note ID:** SGX-DDK-200 · #ddk #research

I distinguish three things often called a DDK:

| Component | Role | Runtime dependency? |
| --- | --- | --- |
| Historical kernel DDK | Historical hardware definitions, initialization, services and bridge references | No automatic dependency: use separately reviewed Linux integration |
| Historical user-mode DDK/SDK | Vendor binaries, historical tools and interfaces; provenance/permissions must be evaluated separately | No for the proposed independent driver |
| Vitrail developer kit | My own build scripts, public-source fact database, encoder fixtures, capture/replay tools, documentation and physical qualification | Development and testing only; runtime ships the driver and required permitted firmware, not the kit |

The public Vitrail `vitrail_ddk` directory is currently a reserved folder, not a complete published kit. Here is the intended data flow, also expanded in the [DFD collection](../ARCHITECTURE-DFD.md#dfd-3--ddk-toolchain-and-evidence-offline-only):

```mermaid
flowchart LR
 PUBLIC["Licensed public references"]:::entity
 HIST["Historical DDK and restricted references"]:::entity
 R(("Research / source classification")):::process
 F[("D1 — Reviewed hardware facts")]:::store
 DEV(("Independent implementation")):::process
 B[("D2 — Candidate builds")]:::store
 QA(("Host / i386 / Mini qualification")):::process
 E[("D3 — Evidence and regressions")]:::store
 PUBLIC -->|Pinned licensed sources| R
 HIST -.->|Observations, not copied code| R
 R -->|Independent specifications, license, test| F
 F -->|Reviewed contracts only| DEV
 DEV -->|Driver and fixtures| B
 B -->|Candidate| QA
 QA -->|Pixels, fence, regressions| E
 E -->|Hypothesis update| R
 classDef entity fill:#ffda36,stroke:#c49000,color:#202020;
 classDef process fill:#a99bff,stroke:#6955cc,color:#202020;
 classDef store fill:#f4f4f4,stroke:#777,color:#202020;
```

When I use a binary as an observation source, I do not present outputs of a vendor tool as an independently developed compiler/disassembler. The original Vitrail provenance explicitly records the historical USSE decoder research shim; it is not part of the independent runtime. For a new driver, establish the allowed corpus and exposure boundary before writing implementations.

## 3. Development tree

**Note ID:** SGX-TREE-300 · #architecture #repository

This is my proposed organization. Only a selected texture/resource helper subset and tests are published in `vitrail-3D` at the time of this guide; the rest of this tree describes intended responsibilities, not existing files or proven capabilities.

```text
vitrail/
├── README.md
├── PROVENANCE.md
├── MESA-PROVENANCE.md
├── ARCHITECTURE-DFD.md
├── vitrail-3D/
│   ├── BUILDING-AN-SGX-DRIVER.md
│   ├── docs/
│   │   ├── capabilities.md
│   │   ├── shader-interface.md
│   │   ├── draw-contract.md
│   │   ├── command-ledger.md
│   │   ├── rasterizer-evidence.md
│   │   └── feature-matrix.md
│   ├── mesa/
│   │   ├── vitrail_screen.c
│   │   ├── vitrail_context.c
│   │   ├── vitrail_state.c
│   │   ├── vitrail_resource.c
│   │   ├── vitrail_surface.c
│   │   ├── vitrail_transfer.c
│   │   ├── vitrail_sampler.c
│   │   ├── vitrail_draw.c
│   │   ├── vitrail_blit.c
│   │   ├── vitrail_fence.c
│   │   ├── compiler/
│   │   │   ├── nir_lower.c
│   │   │   ├── nir_translate.c
│   │   │   ├── usse_ir.c
│   │   │   ├── usse_register_alloc.c
│   │   │   ├── usse_schedule.c
│   │   │   ├── usse_encode.c
│   │   │   ├── vs_link.c
│   │   │   ├── fs_link.c
│   │   │   └── shader_cache.c
│   │   ├── pds/
│   │   │   ├── vertex_fetch.c
│   │   │   ├── varying_link.c
│   │   │   ├── sampler_plan.c
│   │   │   └── task_encode.c
│   │   ├── scene/
│   │   │   ├── vdm.c
│   │   │   ├── viewport_clip.c
│   │   │   ├── ta.c
│   │   │   ├── isp.c
│   │   │   ├── depth_stencil.c
│   │   │   ├── fragment_state.c
│   │   │   ├── pbe.c
│   │   │   └── scene_writer.c
│   │   └── transport/
│   │       ├── drm.c
│   │       ├── buffer_refs.c
│   │       ├── relocations.c
│   │       └── submit.c
│   └── tests/
│       ├── compiler/
│       ├── encoder/
│       ├── resource/
│       ├── draw_state/
│       └── physical/
├── vitrail-uapi/
│   ├── include/drm/vitrail_drm.h
│   ├── docs/
│   │   ├── versioning.md
│   │   ├── resource-roles.md
│   │   ├── scene-submit.md
│   │   └── sync-and-errors.md
│   └── tests/test_abi_layout.c
├── vitrail-krn/
│   ├── device/
│   │   ├── probe.c
│   │   ├── power.c
│   │   └── recovery.c
│   ├── memory/
│   │   ├── gem.c
│   │   ├── mmu.c
│   │   └── gtt.c
│   ├── submit/
│   │   ├── context.c
│   │   ├── validate.c
│   │   ├── relocation.c
│   │   ├── scheduler.c
│   │   ├── irq.c
│   │   └── fence.c
│   └── display/
│       ├── kms.c
│       ├── pageflip.c
│       └── overlay2.c
├── vitrail-2d/
│   ├── fill.c
│   ├── copy.c
│   ├── blit.c
│   ├── format.c
│   └── ownership.c
├── vitrail_vc/
│   └── BUILDING-AN-MSVDX-DRIVER.md
└── vitrail_ddk/
    ├── README.md
    ├── docs/
    │   ├── source-inventory.tsv
    │   ├── hardware-facts.tsv
    │   ├── command-facts.tsv
    │   ├── unknowns.md
    │   └── qualification.md
    ├── tools/
    │   ├── build-host.sh
    │   ├── build-i386.sh
    │   ├── check-abi.py
    │   ├── check-encoder.py
    │   ├── compare-rgba-z24.py
    │   ├── trace-review.py
    │   ├── collect-build-manifest.sh
    │   └── package-evidence.sh
    ├── fixtures/
    │   ├── vertex/
    │   ├── shader/
    │   ├── pds/
    │   ├── command/
    │   └── references/
    ├── cross/i686-bookworm.ini
    └── qualification/
        ├── host/
        ├── i386/
        ├── piglit/
        ├── deqp/
        ├── apitrace/
        └── mini12/
```

A driver can use another layout. Keep the state tracker separate from the hardware compiler, the compiler from the scene writer, and the user-space transport from the kernel's ownership and validation logic. The names above are design examples, not instructions to duplicate an upstream source tree.

### Current public snapshot: inspect before assuming

The [Render-GPU Part 1 commit](https://github.com/reMESA-devgroup/vitrail/commit/e31a76c2a7bad24c991fd7425f2d4cb64399074b) publishes texture binding helpers, resource references, copy/quad planning and a cube-atlas helper, plus focused C tests. Those files are not a complete Gallium compiler, physical driver or compliance suite. In my private experiments, physical rendering has progressed beyond this slice, but a public developer must not assume the missing components are downloadable from this commit.

## 4. Linux DRM and UAPI

**Note ID:** SGX-KRN-400 · #drm #gem #mmu

I would start with read-only discovery and a reversible development kernel. Verify PCI identity and revision, kernel build ID, resource availability and the target's recovery boot. Do not grant unprivileged raw MMIO access.

A UAPI submission must carry bounded descriptors and GEM handles local to a DRM file. The kernel resolves and validates each buffer and access range, holds references for every possible GPU read/write, creates mappings, and applies only known relocation forms. The scene is immutable after validation. An ambiguous submission or timeout must preserve resources until a verified stop condition; never assume a fence error means DMA is idle.

| Interface | Contract |
| --- | --- |
| Capabilities | Versioned, only actually qualified feature bits |
| Context lifetime | Per-file ownership and generation; enforce client isolation |
| Buffer allocation/import/export | Exact layout, permitted access, checked allocation and mapping |
| Submission | Bounded typed scene, command/relocation validation and job identity |
| Synchronization | Correct dependency fences and correlated completion |
| Recovery | Containment after timeout or ambiguous execution, verified reset/stop before reuse |
| Presentation | Distinct acquire/release and display retirement contract |

See the [3D runtime DFD](../ARCHITECTURE-DFD.md#dfd-1--independent-sgx535-3d-path). Build ABI layout and negative cases on host and i386 before any real issue. Validate draw geometry/texture bounds, register field allowlists and all resource access types. Do not bypass kernel protection to raise advertised capabilities.

## 5. Mesa/Gallium frontend and resource state

**Note ID:** SGX-API-500 · #mesa #gallium

The Gallium screen reports device capabilities; the context transforms API state into draws. I would use the existing Mesa state tracker for GLSL, fixed-function translation, state objects and API integration. Do not create a custom per-game renderer. Use versioned shader and state interfaces rather than guessing what a particular application's shader means.

A draw needs immutable snapshots of the relevant state, including VS/FS, inputs, index ranges, uniforms, resources, sampler descriptors, framebuffer, depth/stencil, blend state, viewport, scissor and culling. Each resource reference must survive all deferred work, including frame batching and asynchronous presentation.

I would begin with a qualified private BGRA/Z24 render target; then test normalized viewport and clipping behavior, shared BGRX, EGL/GLX, native Wayland and presentation. Compare real GPU-produced pixels before and after every state change. Keep clear, blit, copy, draw, readback and present in distinct ownership states.

> [!NOTE]
> Opening a GLX or EGL context, seeing a renderer string or compiling shaders is not evidence of physical rasterization. Use correlated completion, correct RGB and depth/stencil, and negative checks.

## 6. NIR, USSE, PDS and shader linking

**Note ID:** SGX-COMP-600 · #nir #usse #pds

```mermaid
flowchart TD
 API["GLSL / generated fixed function"]:::entity
 N(("NIR lowering")):::process
 I(("USSE IR and instruction selection")):::process
 A(("Register allocation and scheduling")):::process
 E(("USSE binary encoder")):::process
 L(("VS–FS and PDS linker")):::process
 C[("D4 — Shader variants / interface metadata")]:::store
 HW["Validated scene writer"]:::entity
 API -->|Shader source / NIR| N
 N -->|Typed operations, IO, control flow| I
 I -->|Legalized intermediate instructions| A
 A -->|Registers, lifetimes, dependencies| E
 E -->|Encoded shader words| L
 L -->|PDS programs, varyings, resource assignments| C
 C -->|Linked programs and metadata| HW
 classDef entity fill:#ffda36,stroke:#c49000,color:#202020;
 classDef process fill:#a99bff,stroke:#6955cc,color:#202020;
 classDef store fill:#f4f4f4,stroke:#777,color:#202020;
```

I would implement a simple verified subset and extend it systematically. The compiler must separately model vertex inputs, vertex outputs and fragment inputs. A shader that uses N varyings or samplers can only be advertised when the entire link and physical execution path supports the requested layouts. Track instruction slots, temporary registers, uniform width, PDS descriptors and stage interface metadata. A host fixture is an implementation test, not a proof of physical behavior.

PDS code handles dispatch and transfer; it is not a substitute for USSE arithmetic. The linker must carry XYZW and the correct varyings/interpolation across stages, with validated constants and texture samplers. Correct scissor/viewport and perspective behavior must not be implemented as a special case for one triangle.

Test progression:

1. Constant output and native position path.
2. Independent vertex uniforms, arithmetic and interpolated colors.
3. One UV texture and sampling modes.
4. Distinct varyings, multiple texture units and texture × color.
5. Mip/LOD, blending, alpha/discard, stencil, depth write.
6. General shader control flow and compiler limits, with truthful capabilities.

For compilation errors, produce a reproducible NIR fixture, register-liveness report and exact emitted command data. If a shader exceeds a qualified limit, report it; do not silently increase a kernel bound.

## 7. Native pipeline: TA, ISP and PBE

**Note ID:** SGX-PIPE-700 · #ta #isp #pbe

See the [native pipeline DFD](../ARCHITECTURE-DFD.md#dfd-2--sgx535-native-pipeline). I would preserve the known-good rasterizer reference while investigating new links. Verify one contract at a time: vertex delivery, shader output XYZW, primitive assembly, clipping, tile/list preparation, visibility/depth, fragment dispatch, and final packing.

In Vitrail's history, a known-good FIRE #3 control and RGBA/Z24 comparison provide a valuable reference. Do not replace a working ISP or TA flow merely because GLX output is black. Compare command data, bindings, position convention and render target of the failing scene against that control.

| Observation | Likely boundary to investigate (not a diagnosis) |
| --- | --- |
| Refused before issue | API state, UAPI, ownership, command validation |
| Retired but no color or depth writes | Primitive delivery, clipping/culling, tile preparation, target bindings |
| Depth correct but color wrong | Fragment task, varyings, sampling, output packing/blending |
| Color correct but wrong depth | Depth state, format, coordinate transform, write mask |
| First draw only | Framebuffer/resource lifetime, repeated state and synchronization |
| Correct offscreen target, wrong window | Shared format, swap/present, fence and consumer lifetime |

Always compare complete result buffers or selected validated regions against an independently generated expected result. Preserve nontrivial guard regions, actual depth, and source buffers to detect destructive side effects.

## 8. 2D, textures and presentation

**Note ID:** SGX-DSP-800 · #2d #texture #kms

I treat 2D as a separate engine and submission route. Implement a bounded same-format copy/fill first, validate exact pixels and untouched edges, then verify coexistence with 3D. No 2D ownership lease should be held indefinitely by an idle Xorg client. Each operation has a distinct lifetime and result.

For textures, begin with a known qualified layout and color format. Verify upload, partial updates, stride, sampler state, wrap/filter, mip levels, swizzle, and independent texture units. Render-to-texture requires ownership transitions between producers and consumers. Compressed formats such as PVRTC1 are distinct texture-format features; never repurpose them as a shortcut for dynamic render targets.

Presentation requires validated exported content, DRI/DRI3 or GBM/EGL integration as appropriate, DRM/KMS ownership and a verified consumer lifetime. A desktop that starts is not a hardware acceleration claim. Native Wayland must be distinguished from XWayland. Refer to [presentation DFD](../ARCHITECTURE-DFD.md#dfd-5--shared-presentation-and-retirement) and [2D coexistence DFD](../ARCHITECTURE-DFD.md#dfd-6--native-2d-and-coexistence).

## 9. Tools, build and qualification

**Note ID:** SGX-QA-900 · #tools #testing

| Tool | Purpose |
| --- | --- |
| Git, Meson, Ninja, GCC/Clang and i686 cross toolchain | Source history, builds, native and i386 binaries |
| `file`, `readelf`, `nm`, `objdump` | Inspect own binary class, ABI, dependencies, symbols and build identity |
| Python, SHA-256, tar, structured manifests | Command comparison, exact result comparison, checkpoints and provenance |
| QEMU i386 user mode, ASan/UBSan | Portable encoders, validation and lifecycle tests, not hardware rendering |
| [apitrace](https://apitrace.github.io/) | Capture API calls and replay controlled applications; compare frame output and first divergent operation |
| [Piglit](https://piglit.freedesktop.org/) | Focused OpenGL and GLES regression testing |
| [Khronos VK-GL-CTS](https://github.com/KhronosGroup/VK-GL-CTS) | dEQP-GLES2 and other conformance tests for advertised profiles |
| [shader-db](https://gitlab.freedesktop.org/mesa/shader-db) | Shader corpus for compiler size and performance comparisons |
| `strace`, kernel tracing, `perf`, `dmesg` | Separate user overhead, ioctl time, real device completion and errors |
| Mini 12 | Physical SGX535 authority; read RGBA/Z24, fences, actual application frames |
| Known-good recovery kernel | Preserve display and ability to recover; no forced unload |

Example workstation shell setup (adapt to distro, do not overwrite target system libraries):

```sh
sudo apt install git build-essential clang meson ninja-build pkg-config \
  python3 python3-mako python3-ply bison flex \
  gcc-i686-linux-gnu g++-i686-linux-gnu libc6-dev-i386-cross \
  qemu-user binutils-i686-linux-gnu libdrm-dev
```

Use a pinned Mesa revision and compatible i386 Mesa/system dependencies. Register your Gallium target before referring to its name in Meson. Stage builds under a private prefix, record the exact driver binaries and module hashes, and test on the intended hardware with a reversible installation. The cross-file and ABI workflow in the [MSVDX handbook](../vitrail_vc/BUILDING-AN-MSVDX-DRIVER.md#10-build-workflow-with-isolation-and-evidence) is reusable for the common toolchain; the 3D and video UAPIs remain distinct.

### Qualification levels

| Level | Requirement |
| --- | --- |
| 0 | Source and license ledger, hardware and ABI identities |
| 1 | Compiler, encoder and bounds fixtures pass host |
| 2 | Same tests pass i386/QEMU; target binaries confirmed |
| 3 | Physical scene completes with verified job/fence identity |
| 4 | Physical RGBA and Z24/stencil match the reference, unchanged regions checked |
| 5 | Repeated draws, multiple resources and relevant format/orientation/state combinations pass |
| 6 | Integrated GL/EGL/GLX, offscreen/FBO/texture/presentation and multiple-client tests pass |
| 7 | Real OpenArena/Minecraft/WebGL frames and interaction qualify, no software 3D fallback |
| 8 | Claimed OpenGL 2.1 / GLES 2.0 capability tests and applicable conformance suite, stability, recovery and lifetime |

A game screenshot is not conformance; a conformance report is not proof of sustained practical stability beyond its tested scope. Keep both.

## 10. Learning routes and diagnostics

**Note ID:** SGX-DBG-1000 · #debug #replay

I would develop in this order, with a known-good physical control and independently reviewable tests:

- Device discovery → resource isolation → qualified clear/copy → private color/depth target.
- Position path → primitive list → real triangle → vertex/fragment variants.
- Texture sampling → mip/LOD → multitexture → blend/discard/stencil.
- Repeated draws → frame batching → resource reuse and sync → shared buffers and presentation.
- apitrace application replay → compare complete outputs → actual application interaction.
- Native Wayland, Xorg, power management, suspend/resume and performance instrumentation.

I collect `device.json`, kernel/module/Mesa/firmware build IDs, shader and command identities, API trace prefix, fence correlation, output RGBA/Z24 hashes, guard-region checks, frame timing and failure logs. Record the physical input/expected result and separate simulated vectors. Do not repeatedly open the same game to discover isolated gaps that a requirement matrix and small regression fixtures could identify first.

Use the DFD as a debugging index: the first missing or incorrect flow identifies the subsystem to inspect. Compare multiple inputs while changing one verified variable at a time. Do not alter the frozen control rasterizer to mask failures elsewhere.

## 11. Release gate

**Note ID:** SGX-REL-1100 · #release

Before I describe an independent driver as ready, I would require a reproducible build, truthful capabilities, public source/notice inventory, consistent ABI pair, native GPU-generated output, isolation and safe resource lifetime, application interaction, recovery and documented limitations. I would ship a reversible package; preserve previous working builds and the stock recovery path. I would not include old proprietary binaries simply to make the new driver run.

The target, profiles and supported operations must be documented precisely. Vulkan, PVRTC extensions, SGX544 support, complete desktop acceleration and power-state recovery are separate scope additions, not consequences of a successful triangle.

I want another developer to be able to implement their own driver without copying Vitrail or the historical vendor driver. The source ledger, diagrams, independent encoder tests and physical experiments are the map, not a shortcut around evidence.

[Back to architecture DFDs](../ARCHITECTURE-DFD.md) · [MSVDX handbook](../vitrail_vc/BUILDING-AN-MSVDX-DRIVER.md) · [Project provenance](../PROVENANCE.md)
