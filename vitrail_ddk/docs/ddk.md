# Building your own driver with Vitrail

This is a development sequence for an independent new driver, not a guarantee that the entire SGX family is supported. SGX535 and SGX544 steppings/platforms must be separately qualified.

| Milestone | Source starting point | Acceptance criterion |
|---|---|---|
| Device detection | public Linux GMA500 DRM/KMS, read-only identity | exact device/revision + recovery |
| Kernel ownership | typed memory/context/bind UAPI and paired handler | per-file lifetime, valid bounds, negatives |
| Gallium scaffold | vitrail_screen.c and Mesa state tracker | API context and honest caps |
| NIR → native shader | USSE encoder/link and validators | instruction semantic and numerical oracle |
| PDS / input | typed descriptors and attribute mapping | controlled VS/FS physically correct |
| Scene / raster | TA/ISP/PBE partial typed job + known reference | physical triangle + color/depth oracle |
| State and textures | resource, sampler, clear, blend, stencil/scissor | independently qualified combinations |
| Presentation | EGL/GLX, X11 DRI3, native 2D, DMA-BUF | actual visible image with safe lifetime |
| Robustness | multi-client isolation and recovery | measured stability, no uncertain release |
| Packaging | exact kernel, Mesa runtime, toolchain, docs | reproducible build, documented recovery |

## DDK reference backlog

The manual contains an implementation guide, not a vendor binary specifications package. The reference publication order is:

| Priority | Reference | Required before completion |
|---:|---|---|
| 1 | VDM / TA / ISP / PBE binary grammar | Every admitted opcode, word, field, relocation, permitted value and verified register/state contract. [Part 1: R140 software metadata grammar](binary-reference.md) is available; raw hardware grammar is incomplete. |
| 2 | Complete USSE ISA | Register banks, predicates, modifiers, instruction decoding, semantic/precision and physical oracles. |
| 3 | PDS ISA and task descriptors | Instruction formats, data-store, DMA/dispatch, relocation, completion. |
| 4 | Initialization, MMU and GPU sequencing | Revision-specific ownership, mapping, power/clock/reset and bounded sequencing. |
| 5 | Synchronization and recovery | Fences, isolation, visible publication, uncertain work retention, recovery and regressions. |
| 6 | Reproducible binary fixtures | Exact source, input bytes, relocation manifest, expected physical results, logs, and failure cases. |

For every entry include precise source/license/revision, permitted values, model and physical evidence. Unknown fields remain unknown. An independent implementation with licensed sources and properly authorized observation has an auditable method; the historical project cannot be labeled retroactively clean-room.

## Proposed release tree

```text
vitrail-3D/       Gallium + native shader/compiler
vitrail-uapi/     paired versioned interface definitions
vitrail-krn/      3D module source, validator, lifetime
vitrail-2d/       typed copy and display integration
vitrail_ddk/      this manual and evidence index
tests/           reproducible fixtures and public inputs
```

This is a proposed source release layout, not an already implemented standalone split. Keep MSVDX, video firmware and MTX experiments outside it. Preserve original attribution, license headers, source identity and any build integration required by Mesa.

## Adding a new GPU revision

Reuse architecture and interfaces where appropriate but do not copy command words across steppings blindly. First identify hardware, then validate an isolated reference job and memory ownership. Add a new device-specific capability only after host, i386 and physical proof. A compiler accepted on a different emulator or a registered PCI ID does not prove execution.

## Build one native path end-to-end

Begin with an exact target revision and existing kernel ownership model. Make a standalone reference semantic triangle and independently compute expected output. Establish the vertex memory, target, submission and output-retirement contracts. Then implement and verify the public numerical launch and MMU helpers without hardware accesses. Use authorized public definitions and separately established physical evidence to fill the target-specific USSE, PDS and VDM/TA/ISP/PBE command grammar. Each revision of this work should have reproducible source, exact build identity, positive and negative cases.

A developer can run the DDK's host examples today to learn the semantic packet, numerical register fields, page-address and PTE model, and resource lifecycle. That establishes a working software skeleton rather than a complete installable 3D driver. Preserve the missing fields and unsupported profiles visibly so a contributor can target a specific research gap instead of reimplementing the whole architecture from guesswork. Continue with [native encoder engineering](native-encoders.md), [kernel execution](kernel-execution.md), and [ISP/PBE](isp-pbe.md).
