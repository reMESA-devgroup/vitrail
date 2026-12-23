# Contributing to Vitrail

Thank you for helping keep legacy graphics hardware useful. The public branch is an experimental review snapshot, not a stable driver distribution.

## Before contributing

1. Read the [architecture](ARCHITECTURE-DFD.md), [3D handbook](vitrail-3D/BUILDING-AN-SGX-DRIVER.md) or [MSVDX handbook](vitrail_vc/BUILDING-AN-MSVDX-DRIVER.md) for the relevant component.
2. Read the applicable provenance files and respect the [license and notices](NOTICE.md). Do not submit code, firmware, binaries, disassembly or confidential material you lack permission to redistribute.
3. Record the origin of hardware claims: exact public source revision, file/symbol, license, independent observation and test. Prefer licensed public references. Disclose unresolved source lineage or use an approved independent reimplementation process; do not attempt to disguise an origin by changing names or formatting.
4. Disclose relevant AI assistance and known limitations. A generated patch needs technical review, provenance review and appropriate tests; a different-looking implementation is not proof of independence.
5. Keep SGX 3D, 2D, MSVDX, DRM/KMS and DDK changes scoped. Avoid unrelated drive-by changes to experimental hardware paths.

## Patch workflow

- Fork, create a focused branch, preserve the original SPDX headers and notices, and add a source record for any reused material.
- Describe the observed problem, affected device/revision and proposed correction.
- Make the smallest coherent change; do not loosen safety/ownership checks to hide a rejected job.
- Include a reproducible test. Clearly distinguish host, cross-compiled i386, emulated and actual hardware results.
- For a UAPI change, identify the paired kernel/userspace revisions, exact struct layout, endpoint version and behavior on mismatches.
- Open a pull request against `vitrail-ng` with the test commands and results, remaining issues and provenance disclosures.

By submitting changes, you represent that you have the right to contribute them under the applicable file license. If the origin or permission is unclear, raise it before opening a patch containing those materials.

## Hardware safety

- Keep the stable driver, known-good boot and recovery route available.
- Do not force-unload active modules, publish arbitrary DMA/register access, disable validation, or release an object whose hardware access may still be active.
- Do not present software rasterization, a successful ioctl, or a signaled fence alone as hardware correctness.
- Do not advertise an API capability until its required behavior is supported and appropriately tested.

See [TESTING.md](TESTING.md) and [SECURITY.md](SECURITY.md).
