# Implementation lab: from a checked draw to an independent driver

This chapter connects the encyclopedia to compileable **published source**. Start here after reading the [draw pipeline](draw.md), then use the [bring-up manual](bringup-manual.md) to qualify a particular board. This is a real developer workflow, not a claim that the published register inventory alone can produce a native 3D scene.

## 1. Get and build the reference code

On a Linux development host:

```sh
git clone --branch vitrail-ng https://github.com/reMESA-devgroup/vitrail.git
cd vitrail
sh vitrail-3D/beta-core/check.sh
sh vitrail-2d/beta-core/check.sh
sh vitrail_ddk/reference/helpers/check.sh
sh vitrail_ddk/tools/driver-lab.sh
sh vitrail_ddk/tools/native-field-lab.sh
```

A successful run demonstrates the public source contracts on the host. No PCI mapping, device open, ioctl, kernel module, software rasterizer or GPU operation is involved in the new lab. A separate physical qualification is mandatory; see [evidence criteria](testing.md).

For a stage-by-stage boundary specification, continue to [native encoder engineering](native-encoders.md) and [kernel execution and presentation](kernel-execution.md). The additional field lab runs exhaustive numerical checks for the public 4 KiB page-table subset, without GPU access.

## Query the implementation atlas from a terminal

The same data as the interactive atlas is available to compiler/driver developers as JSON and a dependency-free CLI.

```sh
python3 vitrail_ddk/tools/ddk_query.py --check
python3 vitrail_ddk/tools/ddk_query.py glDrawElements
python3 vitrail_ddk/tools/ddk_query.py USSE --json
python3 vitrail_ddk/tools/ddk_query.py texture-image
```

The API query returns the signature, corresponding operation, participating units, management obligations, evidence scope, failure modes and implementation source family. The unit query lists the operations involving that hardware unit. A tool can consume the JSON directly; the check validates the full data model and lossless Mesa graph. This is a navigable engineering specification and evidence catalog, not a list of advertised features.

## 2. Separate the frontend and physical backend

| Component | Published starting point | Work required to execute on the device |
|---|---|---|
| API input and semantic draw snapshot | [draw_packet.c](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/draw_packet.c) | real Gallium state capture, viewport and clipping, immutable vertex/index buffers |
| Buffer/resource ownership | [resource.c](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/resource.c) | actual DRM file-scoped handles, GEM object references, MMU mappings, permissions, retirement |
| Shader and texture state | [3D source guide](https://github.com/reMESA-devgroup/vitrail/tree/vitrail-ng/vitrail-3D/beta-core) | verified USSE assembler, PDS input/dispatch and shader linkage |
| Rasterization and target output | [VDM/TA/ISP/PBE pipeline](pipeline.md) | exact, revision-specific binary producer and independently checking kernel validator |
| 2D copy/fill | [vitrail_twod.c](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-2d/beta-core/vitrail_twod.c) | paired kernel adapter, actual GPU address validation and engine completion |
| Interrupt status | [SGX event/BIF decoder](https://github.com/reMESA-devgroup/vitrail/tree/vitrail-ng/vitrail-3D/beta-core/regs) | obtain safe snapshots under the real driver owner; associate events with each submitted job |
| Presentation | [presentation](presentation.md), [resource flows](flows-memory.md) | target retirement, cache visibility, dma-buf import, DRI3/Present or native Wayland consumer |

Do not implement a second PCI owner. Start with the upstream gma500 device lifecycle and extend it with separately reviewed resource and execution components. Kernel-side validation must not trust a producer or the diagnostic model.

## 3. The first host-side triangle

The lab invokes the actual `remesa_draw_packet_build` and `remesa_draw_packet_validate` functions with three finite projected vertices, depth in [0, 1], W = 1, and three indices. The current helper admits a 32×32 semantic snapshot and one flat ARGB color. It does **not** represent an RGB-interpolated shader or native VDM/PDS/USSE binary.

One invalid index is refused without altering the previously accepted packet. This establishes the producer's host transaction contract; the kernel must check all access separately.

## 4. Use resource state as an executable specification

The same lab uses `remesa_resource_init`, `remesa_resource_map`, `remesa_resource_begin`, `remesa_resource_retire`, `remesa_resource_publish` and `remesa_resource_readable`. It tests that a resource is unreadable before publication, an incorrect operation identity is rejected, and an in-flight object cannot be unmapped. The simulated receipt in the lab is not real hardware evidence.

A production implementation needs physical DMA and MMU lifetime rules, independent validation of the receipt, interrupt synchronization, recovery on ambiguous completion and per-client isolation. Never reuse a buffer with potentially outstanding GPU access.

## 5. Prepare a real engine-specific backend

For 2D, implement the public field-based copy/fill contract, including the [2D command datasheet](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-2d/beta-core/docs/02-command-datasheet.md). Use the native packer's checked resource spans and independent kernel ownership checks. A successful host pack is not permission to submit words to MMIO.

For 3D, connect a reviewed native encoder behind an explicit typed interface, not by casting the host draw structure into a GPU buffer. Review [USSE](usse.md), [PDS](pds.md), [binary metadata](binary-reference.md), [public register fields](public-registers.md), and the [native contract boundary](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/docs/07-native-contract-boundary.md). The publicly documented R140 metadata is a software contract, not an executable native command stream.

## 6. What a physically runnable independent triangle needs

- An exact revision manifest with the device identity, boot and recovery path.
- A verified initialization, power, clock, MMU and interrupt sequence with one owner.
- Fully specified native PDS task records and shader instruction words, including registers, masks, phase termination and linkage.
- Verified VDM, TA, DPM, ISP and PBE stream grammar, descriptor addresses and alignment, resource access and target layout.
- Proof of retirement, physical pixels, depth/stencil preservation, and consumer publication.
- Negative cases for short buffers, foreign handles, aliasing, unsupported state, MMU faults and ambiguous completion.

Open [the reference backlog](ddk.md) to identify requirements that still need independent sources or physical evidence. Do not transfer words between SGX535, SGX543 and SGX544 based on family name alone. A developer can build and qualify the published portable contracts today; a complete public native 3D driver remains blocked until the missing revision-specific inputs are established.

## 7. Extend one feature at a time

Use a known-good physical reference and vary only one independently documented feature, comparing the full output to an independent numerical oracle. Record toolchain, source SHA, target revision, exact expected output, completed operations, faults and known limitations. Apply the same process to texture formats, depth/stencil, blend, queries, and native presentation. The [operation catalog](atlas.md) links each operation to participating functional units, inputs, expected outputs and failure classes.

Preserve original notices, source licenses, and field-level provenance. See the repository's existing [PROVENANCE.md](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/PROVENANCE.md) and [NOTICE.md](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/NOTICE.md).
