# Vitrail DDK — independent driver development kit

I use **DDK** here to mean the development kit I intend to provide for people building their own drivers: public-source fact inventories, build recipes, command fixtures, compiler and resource tests, capture/replay tooling, and physical qualification procedures.

> [!NOTE]
> This folder contains the reference entry point, extracted register/errata tables, a bounded USSE/PDS/command reference and host-only register arithmetic helpers. The complete SGX535 ISA, hardware command grammar, remaining test tooling and a qualified runtime are not all published or established. The larger tree below is an intended design.

## Complete engineering encyclopedia

- [Full manual and index](docs/index.md)
- [Hands-on implementation lab](docs/implementation-lab.md)
- [Draw pipeline, RGB interpolation, vertex transport and rendering](docs/draw.md)
- [122 operation contracts and 22 hardware units](docs/atlas.md)
- [Board-side bring-up and recovery](docs/bringup-manual.md)
- [Public online interactive manual](https://remesa-nightly-vitrail-ddk.tunedgiraffe2048.chatgpt.site/)

The source of the interactive documentation is now included in this folder. To build it in a Python virtual environment:

```sh
cd vitrail_ddk
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
zensical build --clean
zensical serve
```

The secondary Mesa graph is provided as lossless gzip data. Modern browsers load it directly, or run `python tools/restore_atlas.py` before building to restore the original JSON. See [graph identity and reproduction](docs/assets/atlas/README.md).

From the repository root, run `python3 vitrail_ddk/tools/ddk_query.py --check` to validate the full atlas, or query `glDrawElements`, `USSE`, `PBE`, and other operations with that CLI. Then run `sh vitrail_ddk/tools/driver-lab.sh` to exercise the actual public draw and resource APIs. This is host-side evidence, not GPU execution. The incomplete native command/ISA specifications and combined runtime remain explicitly gated.

## Hardware reference

- [Reference index](reference/README.md)
- [USSE ISA](reference/USSE-ISA.md)
- [PDS](reference/PDS.md)
- [Registers and machine-readable table](reference/REGISTERS.md)
- [Command streams](reference/COMMAND-STREAM.md)
- [R140 binary scene metadata, field by field](docs/binary-reference.md)
- [Hardware errata](reference/ERRATA.md)
- [Implementation coverage](reference/COVERAGE.md)
- [Pinned source manifest](reference/SOURCES.md)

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
