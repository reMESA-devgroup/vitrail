# Vitrail DDK — independent driver development kit

I use **DDK** here to mean the development kit I intend to provide for people building their own drivers: public-source fact inventories, build recipes, command fixtures, compiler and resource tests, capture/replay tooling, and physical qualification procedures.

> [!NOTE]
> This folder currently contains the documentation entry point. The full kit, test tooling and research artifacts are not all published yet. The tree below is an intended design, not a description of an existing downloadable SDK.

## Developer map

- [Architecture and DFDs](../ARCHITECTURE-DFD.md) — SGX3D, MSVDX, 2D, DDK research path, UAPI and presentation.
- [Independent SGX535 driver handbook](../vitrail-3D/BUILDING-AN-SGX-DRIVER.md) — hardware, shader stages, kernel contracts and development tree.
- [Independent MSVDX driver handbook](../vitrail_vc/BUILDING-AN-MSVDX-DRIVER.md) — from firmware admission to decode, NV12 and display.
- [Source provenance](../PROVENANCE.md) and [Mesa provenance](../MESA-PROVENANCE.md).
- [MSVDX methodology](../MSVDX-METHODOLOGY.md) and [command-level provenance](../vitrail_vc/COMMAND-PROVENANCE.md).

## Planned tools and evidence organization

```text
vitrail_ddk/
  README.md
  docs/                 # fact ledger, notices, architecture and unknowns
  cross/                # pinned toolchain descriptions
  tools/                # build, ABI, encoder and evidence utilities
  fixtures/
    shader/             # independently authored shader fixtures
    pds/                # reviewed PDS interface/encoding cases
    command/            # bounded command serialization cases
    resources/          # layout, reference lifetime, isolation cases
  qualification/
    host/               # compiler/validator fixtures
    i386/               # target ABI checks
    apitrace/           # trace inputs and independent comparisons
    piglit/             # focused OpenGL regression results
    deqp/               # declared GLES validation scope
    mini12/             # real output hashes, fences, build identity
```

## Historical PowerVR DDK is separate

I have used historical resources from the [TI/Imagination kernel DDK](https://git.ti.com/cgit/graphics/omap5-sgx-ddk-linux/) and studied historical [user-mode DDK/SDK distributions](https://git.ti.com/cgit/graphics/omap5-sgx-ddk-um-linux/), as documented in my provenance. These are distinct from the independent toolkit described here. Individual licenses, revisions and device applicability govern what can be reused. I do not distribute proprietary binaries or their disassembly as part of this kit, or present them as a runtime dependency.

I want the DDK to make driver development repeatable: an independently verified fact, a deterministic encoder fixture, a paired source/build identity, and a physical test that establishes the scope of the result.
