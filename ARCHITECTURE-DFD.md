---
title: Vitrail architecture — Data Flow Diagrams
tags: [vitrail, dfd, sgx535, msvdx, ddk, drm, gallium]
status: architectural-map
---

# Vitrail architecture: Data Flow Diagrams (DFD)

I use these diagrams to explain where inputs go, which component transforms them, and who owns the resulting data. They are logical data-flow diagrams, not register-level captures, and not a claim that every proposed route is physically qualified. My historical kernel and Mesa research are described in [PROVENANCE.md](PROVENANCE.md) and [MESA-PROVENANCE.md](MESA-PROVENANCE.md).

## Notation

| Symbol | Meaning |
| --- | --- |
| Yellow rectangle | External entity: application, window system, display, developer or reference source |
| Purple circle | Process: a component that transforms, validates or transfers data |
| Grey data-store symbol | Buffer, command stream, cache, evidence or resource repository |
| Labelled arrow | Data or ownership/dependency transferred; direction is meaningful |
| Dashed arrow | Offline research/build relationship or proposed flow, not a runtime data path |

I use Level 0 for the external context and Level 1/2 to decompose processes. The diagrams deliberately separate the SGX rendering engine, 2D engine, MSVDX decoder and display. The PowerVR DDK is not drawn as a runtime dependency of the independent Gallium driver; the historical DDK belongs to the research and reference boundary.

## DFD 0 — System context

```mermaid
flowchart LR
 APP["3D applications<br/>Games / OpenGL / GLES / WebGL"]:::entity
 VIDEO["Video applications<br/>FFmpeg / browser / player"]:::entity
 WM["Xorg / Wayland compositor"]:::entity
 DRIVER(("0<br/>Vitrail<br/>device driver")):::process
 LCD["Display / LVDS"]:::entity
 APP -->|Draw state, shaders, buffers| DRIVER
 DRIVER -->|Results, capabilities, fences| APP
 VIDEO -->|H.264 parameters and bitstream| DRIVER
 DRIVER -->|NV12 surfaces and decode status| VIDEO
 WM -->|Presentation and plane requests| DRIVER
 DRIVER -->|Shared buffers and completion| WM
 DRIVER -->|Scanout pixels| LCD
 classDef entity fill:#ffda36,stroke:#c49000,color:#202020;
 classDef process fill:#a99bff,stroke:#6955cc,color:#202020;
 classDef store fill:#f4f4f4,stroke:#777,color:#202020;
```

## DFD 1 — Independent SGX535 3D path

```mermaid
flowchart TD
 A["GL / GLES application"]:::entity
 WIN["Xorg / Wayland"]:::entity
 F(("1.1<br/>GLX / EGL / Mesa frontend")):::process
 G(("1.2<br/>Gallium state and draw context")):::process
 C(("1.3<br/>NIR → USSE and PDS compiler")):::process
 S(("1.4<br/>Scene and state encoder")):::process
 K(("1.5<br/>DRM UAPI admission and kernel scheduler")):::process
 H(("1.6<br/>SGX535 execution")):::process
 P(("1.7<br/>Presentation")):::process
 D1[("D1 — CSOs and shader cache")]:::store
 D2[("D2 — Vertex/index/texture GEM BOs")]:::store
 D3[("D3 — Validated command and mapping state")]:::store
 D4[("D4 — COLOR / Z24(S8) render targets")]:::store
 D5[("D5 — Job and fence records")]:::store
 A -->|API calls| F
 F -->|Gallium state and draws| G
 G -->|Shader IR / linked interface| C
 C -->|Executable program and metadata| D1
 D1 -->|Program variant| S
 G -->|Resource state, geometry and draw parameters| S
 G -->|Uploads and reference ownership| D2
 D2 -->|Resource handles and bounds| S
 S -->|Typed scene, relocations and handles| K
 K -->|Validated packets and pinned mappings| D3
 D3 -->|Issued work| H
 D2 -->|GPU reads| H
 H -->|GPU color and depth writes| D4
 H -->|Correlated completion / IRQ| K
 K -->|Job result and fence| D5
 D4 -->|Completed color buffer| P
 D5 -->|Producer dependency| P
 WIN -->|Acquire / present| P
 P -->|Exported buffer, present status| WIN
 D5 -->|Status and synchronization| G
 classDef entity fill:#ffda36,stroke:#c49000,color:#202020;
 classDef process fill:#a99bff,stroke:#6955cc,color:#202020;
 classDef store fill:#f4f4f4,stroke:#777,color:#202020;
```

**Contract:** User-mode state is not trusted merely because Mesa produced it. The kernel checks the recognized command form, object ownership, relocations, ranges and resource lifetime. A completion receipt does not independently prove that the correct pixels were rendered. Presentation consumes the color target only after its producer dependency is satisfied. Shared-buffer lifetime extends until consumers finish.

## DFD 2 — SGX535 native pipeline

```mermaid
flowchart TD
 HOST["Validated host scene"]:::entity
 REQ(("2.1<br/>Vertex data master / PDS")):::process
 VS(("2.2<br/>USSE vertex program")):::process
 MTE(("2.3<br/>Vertex assembly, clipping and culling")):::process
 TA(("2.4<br/>Tile accelerator / binning")):::process
 ISP(("2.5<br/>ISP visibility and depth/stencil")):::process
 FS(("2.6<br/>PDS + USSE fragment / texture path")):::process
 PBE(("2.7<br/>Pixel backend / target store")):::process
 IRQ(("2.8<br/>Correlated hardware completion")):::process
 V[("D6 — Vertex, index and uniform data")]:::store
 PARAM[("D7 — Parameter memory / regions")]:::store
 TEX[("D8 — Texture surfaces / sampler state")]:::store
 Z[("D9 — Depth/stencil surface")]:::store
 COLOR[("D10 — Color target")]:::store
 HOST -->|Validated state and descriptors| REQ
 V -->|Attributes and indices| REQ
 REQ -->|Vertex task and inputs| VS
 VS -->|Position XYZW and varyings| MTE
 MTE -->|Clipped primitives| TA
 TA -->|Tile/primitive records| PARAM
 PARAM -->|Tile visibility input| ISP
 Z -->|Existing depth/stencil| ISP
 ISP -->|Visible fragment work / interpolants| FS
 TEX -->|Sampling data| FS
 FS -->|Color and visibility feedback where qualified| PBE
 ISP -->|Qualified depth/stencil writes| Z
 PBE -->|Color result| COLOR
 PBE -->|Terminal render event| IRQ
 IRQ -->|Fence and status| HOST
 classDef entity fill:#ffda36,stroke:#c49000,color:#202020;
 classDef process fill:#a99bff,stroke:#6955cc,color:#202020;
 classDef store fill:#f4f4f4,stroke:#777,color:#202020;
```

This is a conceptual SGX535 tile-based path: individual pass types, visibility feedback, storage ordering and packet layouts depend on the verified hardware contract. It is not a recovered or published proprietary command grammar.

## DFD 3 — DDK, toolchain and evidence (offline only)

```mermaid
flowchart LR
 KD["TI / Imagination kernel DDK<br/>public, per-file licenses"]:::entity
 UM["Historical user-mode DDK / SDK<br/>restricted reference material"]:::entity
 PUB["Linux DRM / Mesa / public specifications"]:::entity
 MINI["Physical Mini 12<br/>authorized experiments"]:::entity
 A(("3.1<br/>Source and hardware research")):::process
 B(("3.2<br/>Review and classify hardware facts")):::process
 C(("3.3<br/>Independent implementation")):::process
 T(("3.4<br/>Host / i386 / physical tests")):::process
 D1[("D11 — Source hashes and notices")]:::store
 D2[("D12 — Reviewed fact ledger")]:::store
 D3[("D13 — Vitrail branches and builds")]:::store
 D4[("D14 — RGBA / Z24 / trace evidence")]:::store
 KD -.->|Licensed facts, version identity| A
 UM -.->|Historical observations only| A
 PUB -->|Documented interfaces| A
 A -->|Source records| D1
 D1 -->|Pinned evidence| B
 MINI -->|Controlled observations| B
 B -->|Accepted specification / unresolved facts| D2
 D2 -->|Reviewed implementable contracts| C
 C -->|Code and test fixtures| D3
 D3 -->|Exact candidate build| T
 T -->|Controlled job and output comparison| MINI
 MINI -->|Pixels and receipts| D4
 D4 -->|Independent validation results| B
 classDef entity fill:#ffda36,stroke:#c49000,color:#202020;
 classDef process fill:#a99bff,stroke:#6955cc,color:#202020;
 classDef store fill:#f4f4f4,stroke:#777,color:#202020;
```

The dotted historical references do **not** license copying proprietary DDK code. They do not attest to a clean room. I record the historical **kernel DDK** and **user-mode DDK/SDK** separately. The kernel source reference is [TI's SGX DDK](https://git.ti.com/cgit/graphics/omap5-sgx-ddk-linux/); the user-mode distribution is [separate](https://git.ti.com/cgit/graphics/omap5-sgx-ddk-um-linux/). My provenance records the particular historical commits and source restrictions. I do not assume a TI OMAP binary can substitute for a Poulsbo driver. The `vitrail_ddk` folder is intended for Vitrail's own developer kit and reviewed references, not redistribution of the proprietary DDK.

## DFD 4 — MSVDX H.264 decode

```mermaid
flowchart TD
 APP["VA-API application"]:::entity
 P1(("4.1<br/>Mesa VA frontend / Gallium Video")):::process
 P2(("4.2<br/>Picture, slice and DPB validation")):::process
 P3(("4.3<br/>MSVDX packet and state encoder")):::process
 P4(("4.4<br/>DRM validation / mapping / job")):::process
 P5(("4.5<br/>MSVDX decoder + MTX firmware")):::process
 P6(("4.6<br/>Surface sync and export")):::process
 C[("D15 — Bitstream, references, command BOs")]:::store
 V[("D16 — NV12 decode surfaces")]:::store
 F[("D17 — Job and producer fences")]:::store
 X["Player / compositor"]:::entity
 APP -->|Picture parameters and bitstream| P1
 P1 -->|Gallium decode parameters| P2
 P2 -->|Validated picture and slice state| P3
 P2 -->|Reference and bitstream ownership| C
 C -->|Resource handles| P3
 P3 -->|Encoded commands, typed relocations| P4
 P4 -->|Validated and mapped work| P5
 C -->|Authorized inputs and references| P5
 P5 -->|Decoded NV12| V
 P5 -->|Correlated completion| P4
 P4 -->|Job result| F
 V -->|Producer surface| P6
 F -->|Dependency and status| P6
 P6 -->|Surface / DMA-BUF descriptor| X
 P6 -->|Decode result| APP
 classDef entity fill:#ffda36,stroke:#c49000,color:#202020;
 classDef process fill:#a99bff,stroke:#6955cc,color:#202020;
 classDef store fill:#f4f4f4,stroke:#777,color:#202020;
```

See [MSVDX independent development handbook](vitrail_vc/BUILDING-AN-MSVDX-DRIVER.md) and [command provenance](vitrail_vc/COMMAND-PROVENANCE.md). I keep the RENDEC firmware-derived research and the SGX3D command language independent.

## DFD 5 — Shared presentation and retirement

```mermaid
flowchart LR
 GPU["SGX535 / 2D producer"]:::entity
 VID["MSVDX producer"]:::entity
 WM["Xorg / Wayland / player"]:::entity
 P1(("5.1<br/>Buffer export and acquire")):::process
 P2(("5.2<br/>DRM/KMS plane ownership")):::process
 P3(("5.3<br/>Display fetch")):::process
 P4(("5.4<br/>Retirement and reuse")):::process
 D1[("D18 — RGB / NV12 GEM storage")]:::store
 D2[("D19 — Producer and consumer fences")]:::store
 D3[("D20 — Pinned display leases")]:::store
 LCD["Panel"]:::entity
 GPU -->|RGB result| D1
 VID -->|NV12 result| D1
 GPU -->|Producer completion| D2
 VID -->|Producer completion| D2
 D1 -->|DMA-BUF / GEM and planes| P1
 D2 -->|Ready dependency| P1
 WM -->|Presentation request| P1
 P1 -->|Acquired qualified buffer| P2
 P2 -->|Reader lease and current plane| D3
 D3 -->|Pinned source| P3
 P3 -->|RGB / Overlay2 pixel fetch| LCD
 P3 -->|Qualified physical retirement evidence| P4
 D3 -->|Old allocation ownership| P4
 P4 -->|Consumer release only after proven stop| D2
 D2 -->|Safe-reuse condition| D1
 classDef entity fill:#ffda36,stroke:#c49000,color:#202020;
 classDef process fill:#a99bff,stroke:#6955cc,color:#202020;
 classDef store fill:#f4f4f4,stroke:#777,color:#202020;
```

The final retirement flow is a **required design**, not a claim that Overlay2 safe DMA retirement is already qualified. A latch observation is not proof that the display has stopped accessing the previous buffer. Preserve ownership until the relevant condition has been demonstrated.

## DFD 6 — Native 2D and coexistence

```mermaid
flowchart LR
 X["Xorg / application copy or fill"]:::entity
 G(("6.1<br/>2D command preparation")):::process
 K(("6.2<br/>DRM admission / arbitration")):::process
 H(("6.3<br/>2D hardware")):::process
 D[("D21 — Source and destination BOs")]:::store
 F[("D22 — Per-operation fences")]:::store
 THREE["SGX535 3D client"]:::entity
 X -->|Rectangles, colors and handles| G
 G -->|Validated operation request| K
 THREE -->|Independent 3D request| K
 K -->|Operation-scoped ownership| H
 D -->|Source pixels| H
 H -->|Destination pixels| D
 H -->|Correlated retirement| K
 K -->|Result / ownership release| F
 F -->|Completion| X
 classDef entity fill:#ffda36,stroke:#c49000,color:#202020;
 classDef process fill:#a99bff,stroke:#6955cc,color:#202020;
 classDef store fill:#f4f4f4,stroke:#777,color:#202020;
```

I do not equate successful hardware 2D fills/copies with a fully accelerated Xorg desktop. Likewise, GLX/EGL context creation does not establish physical 3D rendering. Each operation needs independently verified output and lifetime.

## Read next

- [Building an independent SGX535 driver](vitrail-3D/BUILDING-AN-SGX-DRIVER.md)
- [Building an independent MSVDX driver](vitrail_vc/BUILDING-AN-MSVDX-DRIVER.md)
- [Project provenance](PROVENANCE.md)
- [Mesa provenance](MESA-PROVENANCE.md)
- [MSVDX methodology](MSVDX-METHODOLOGY.md)

