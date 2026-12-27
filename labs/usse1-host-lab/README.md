# Vitrail USSE1 host research lab

Experimental infrastructure for the USSE1 generation, not a hardware driver release. The goal is to reuse the compiler's architecture-neutral work without assuming that native program encodings, device mappings or firmware ABIs are identical.

## What actually runs

The R4 research entrypoint selects a PSB535 host reference or a generic USSE1 host experiment, runs strict semantic vertex/fragment shader validation, scalarizes accepted position and opaque constant-colour programs, propagates typed COPY/COMPOSE4 aliases, and performs exact-bit constant value numbering. It serializes the original virtual-register plan and uses its deterministic identity for a symbolic PDS launch/relocation plan. Both stages must have identical operation/owner/generation metadata; the declared allocation windows are bounded, aligned and disjoint. Recheck rebuilds the IR and compares the complete plan and current mapping identity; it does not acquire BOs or prove physical GPU ownership. Canonical textured shaders are recognized at semantic level only and are refused by the scalar backend.

The independent host mip packing component combines byte-channel permutation and rectangular POT Y-first Morton tile order in one pass, validates all levels before writing and rejects unsafe alias/capacity/offset cases. It is not a native texture descriptor, a GPU rendering fallback or proof of hardware fetch semantics. The standalone extract omits all native dimension metadata.

The target selector is **not** a kernel or Mesa device matcher. Its NATIVE phase returns ENOTSUP; neither target enables execution. Synthetic 28/32-bit address limits and alignment are test inputs, not hardware findings. The two profiles share a host implementation, while driver ABI and native ISA/packet contracts remain separate and unresolved. There is no firmware, native machine code, kernel submission, MMIO, executable code upload, Gallium registration or claim of GL/GLES conformance in this lab.

## Reproduce

On a Linux host with a C11 compiler and make:

    make check

The standalone candidate passed fresh compilation on GCC 16.1 on a Windows x86-64 host (POSIX ESTALE supplied as a host-only compatibility define), with -O2 -Wall -Wextra -Werror:

- 256 actual shader-stage lower/PDS parity results; 1,028 transactional/refusal checks; two canonical textured semantic classifications (not scalar lowerable).
- 1,116 independently computed POT chains in all three byte orders; 5,580 transactional refusals.

The parent R4 full-source implementation previously passed native Linux x86-64 host, ASan/UBSan (leak detector off under ptrace) and i386 QEMU N270. These are not a fresh i386 or sanitizer run of this extract. No physical execution of this extract has been performed.

## Independent API fixture

The separate api-fixture source is an ordinary EGL/GLES2 application and is not Vitrail acceleration. With an already installed compatible EGL/GLES2 development stack and authorized SGX hardware, build with make in api-fixture and run ./sgx-api-fixture with the expected exact renderer string as the sole argument. It requires a matching SGX renderer string, indexed triangles, a texture, FBO and 16x16 pbuffer. The expected result is four exact 8x8 red/green/blue/yellow quadrants; logs record the API result only. No fallback is selected. A renderer string and pixel match do not prove GPU execution; actual native submission/retirement evidence must be obtained independently. This fixture source is included for future qualification, not claimed run here.

## Evidence and provenance

Code is drawn from independently implemented Vitrail host-semantic components and tests, with MIT notices retained. Original CPU schema types and semantics were based on licensed Mesa/NIR interfaces, but this standalone lab does not link Mesa or copy a proprietary binary. The source extract deliberately excludes uncertain native encoders, CPU binary-producer reconstructions and vendor DWARF metadata. This is not a certification of the provenance of the complete Vitrail development tree. SOURCE-MAP.md records exact slices and local extraction differences.

Remaining work: independent native instruction and launch qualification, context/memory/channel/retirement integration, correct pixels on real hardware, then feature and performance validation. No registration or capability advertisement until those gates pass.
