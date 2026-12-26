# Vitrail Rust policy experiments

Historical, original reMESA/Vitrail policy modules recovered from the December 17–19, 2026 development checkpoints. They are independent of any proprietary firmware. This directory is a source reference and standalone test fixture, not the active PhantomX driver, a new GPU backend, a full Rust rewrite of DRM/Mesa, or an OpenGL/Vulkan conformance claim. No firmware or executable binaries are included.

## Modules

- `draw-policy/vitrail_draw_policy.rs` (MIT): a `no_std` Gallium routing decision function. Its C ABI consumes already-validated frontend state, selects an existing route, or refuses an invalid one. It does not issue GPU instructions, allocate resources, or authorize execution. The packed-four admission predicate is specific to the historical lab path and is not advertised support.
- `sap/remesa_sap_policy.rs` (GPL-2.0-only): a `no_std` policy helper for the historical FIRE436 kernel experiment. It checks numerical range/alignment, exclusive backing conditions, and sorted PFNs for duplicates. C retains ownership, locking, IRQs, mapping, synchronization and retirement. Do not call the pointer-based API without the documented caller-owned valid array and bounds.
- `sap/Kbuild-sap-rust.mk`: the historical i486 kernel build fragment, not a patch to install on a current kernel.

The Rust source is preserved exactly from the archived fixtures; the C test-only relocation header was made standalone by replacing its broader private header dependency with standard integer/error types. No unrelated ISA or register declarations are required to test the two policies.

## Reproduce on a Linux development host

Requires a Rust compiler supporting edition 2021, a C compiler, and binutils. Run:

```sh
sh test-host.sh
```

This compiles both Rust modules into host objects and links the archived C parity harnesses. It runs only software tests and never accesses a GPU. i386 kernel integration additionally needs the matching Linux headers, an i686 Rust target/library, and the historical paired source; the included build fragment does not install a module or configure the system.

## Historical evidence and limits

- December 17 draw policy: 524,288 C/Rust route comparisons and 12,096 packed-four eligibility checks in both amd64 and i386/QEMU; the archived `vitrail_screen.c` and Rust object compiled for i386. This source fixture did not qualify a native draw on its own.
- December 19 SAP: 5,103,685 parity assertions each in amd64 and i386/QEMU; the historical antiX i386 module was built. The recorded parity log is separate from physical FIRE #3 results.
- This publication rechecked the archive hashes, exact Rust source and C harness compilation. The Rust compiler is unavailable in the current publishing environment; the archived Rust parity results were not rerun here. The code is not integrated into the current V4A/R255 runtime and does not claim a measured performance improvement.

The archived test outputs under each module are historical evidence, not new hardware tests. The SAP Rust file is GPL-2.0-only, not covered by the root MIT license; see [GPL-2.0-only](LICENSES/GPL-2.0-only.txt). The draw policy and its C reference are MIT as marked in the files; the repository's MIT notice applies to those files.

## Source archive integrity

- `reMESA-Packed4-Rota-Rust.tar.gz`: SHA-256 `3beae9f5db59e9743b0e9fef99607cd45f389fa4b9001586838cdd44bd2ab81b`.
- `reMESA-FIRE436-SAP-Rust-i386.tar.gz`: SHA-256 `d95f5a58b3ef95720c918187ac0ae8988e6ed7d272292b752877e31623414009`.

Only the project-authored Rust policies, associated narrow C parity fixtures, historical test summaries, and licensing are published here. No historical vendor binaries, external hardware headers or full private checkpoints are redistributed.
