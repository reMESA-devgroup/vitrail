# R140 conformance and stability audit

**24 December 2026; physical Dell Inspiron Mini 12, Intel Poulsbo SGX535 rev121.** Paired R139 Mesa 25.2.0 runtime + R140 V3 kernel 5.10.240. This is a scoped regression and capability audit, **not** a Khronos conformance result. No target VAIO P execution is claimed.

## Actual context report

| Query | Observed |
|---|---|
| Desktop GL compatibility profile | OpenGL 1.3 Mesa 25.2.0; no exposed core profile |
| GLES | OpenGL ES 2.0 Mesa 25.2.0 |
| GLSL ES | 1.0.16 |
| EGL | 1.4; tested config conformant flag 0 |
| Native renderer (GL/EGL) | reMESA / PowerVR SGX535 (experimental) |
| Direct rendering | Yes; glxinfo acceleration capability flag reports no |
| Browser WebGL | WebGL 1.0; browser masks renderer as Apple GPU; native receipts and pixel oracle establish the actual tested GPU route |

The reporting flag is not silently changed to imply qualification. Native physical rendering is verified independently by target pixel results and retirement receipts. OpenGL 2.1 remains a target, not an exposed version in this profile. GLES3 was refused.

## Physical regression

Five independent fixture processes in one isolated Xorg test boot, all exit zero:

| Workload | Runs | Matching pixel comparisons | Native 3D retirements |
|---|---:|---:|---:|
| R139 render / sample / return to same target, EACCES regression | 2 | 1,056,768 | 6 |
| R136 two-interpolant coverage / square root, 64×64 | 2 | 16,384 | 4 |
| R136 blend and scissor, 1024×218 | 1 | 446,464 | 2 |
| **Total** | **5** | **1,519,616** | **12** |

No mismatching or out-of-rectangle pixels in these fixtures. The EACCES regression reclaimed only idle cached CPU mappings under the existing guard. The new kernel-log records included those two expected reclamation messages and backlight activity, with no new GPU reset or MMU-fault line in the captured interval. Samples of successful scene ioctl duration: min 155.336 ms, median 253.130 ms, max 271.512 ms. These are scene latencies, not FPS.

Available memory before/after: 753/751 MiB; swap use 0 MiB both times. Disk free unchanged at 280 MiB. This is a short test, not a sustained leak or workload stress proof.

The separate local WebGL 1.0 regression returned 496 red/nonblack pixels, no reported GL errors and seven native retirements. Minimum reported available memory 587 MiB. The previously qualified visible-window oracle was not repeated by this particular test. No application or WebGL extension suite was run.

## Browser-exposed limits versus ES 2.0 minima

Minimum values from the [Khronos OpenGL ES 2.0 specification](https://registry.khronos.org/OpenGL/specs/es/2.0/es_full_spec_2.0.pdf), section 6.2 implementation-dependent values. Observed values were queried in the WebGL 1.0 context, not by a complete independent EGL/GLES2 limit suite.

| Limit | ES 2.0 minimum | Observed |
|---|---:|---:|
| Vertex texture units | 0 | 0 |
| Combined texture units | 8 | 8 |
| Fragment texture units | 8 | 8 |
| 2D texture extent | 64 | 2048 |
| Cube texture extent | 16 | 256 |
| Vertex attribute count | 8 | 9 |
| Varying vectors | 8 | 8 |
| Vertex uniform vectors | 128 | 128 |
| Fragment uniform vectors | 16 | 16 |

Numeric values at or above the minimum do not establish that all legal programs work. Vertex texture fetch is an optional capacity to improve, not a mandatory ES 2.0 minimum. Extension strings alone do not qualify extensions.

## What remains for conformance

1. Primitive modes: GLES2 requires points, lines, line strip, line loop, triangles, triangle strip and triangle fan. The audited native capability mask is triangle-focused; the historical linked topology test explicitly rejects native lines. Verify frontend lowering and real output separately before any support claim.
2. Shader precision/operations, legal uniforms/varyings, dynamic indexing and all sampler cases. Verify clipping, interpolation and numerical behavior across program classes.
3. Complete texture filtering/mips, cube completeness, formats, uploads/subimages, FBO attachment combinations, readback and pixel-store behavior.
4. Full depth/stencil, blend/scissor, viewport, error and state transitions. Known fixtures are partial, not an exhaustive matrix.
5. Repeated context creation/destruction, memory pressure, multi-client isolation, reset and recovery, presentation and sustained workloads.
6. Run the appropriate dEQP/CTS and desktop Piglit campaigns on the actual native route. They were not installed/run in this round. Track passes, failures and skips; do not treat absent tests as passes.

## Evidence identity

- R140 Mini kernel V3 SHA-256: `c5d93a2848a7dd95e0fb8198bbbfc1a1cb3c47a4a6061e602b232d17919c31cf`.
- R139 libgallium SHA-256: `15e3d43d61a06e601929979b1bd88724be522b545b11a577c3fb142d3b7731fa`.
- Five-fixture archive (retained privately) SHA-256: `28ba0690100a8b6a1da49e13db3385d35e49b9ad83ad5d74e6ce2c17dbb7299d`.
- Local WebGL archive (retained privately) SHA-256: `cd0a1ae592bfd16f4a74d47f44d3117767d3c16ffe7f7458c1164ace6afa4399`.

Reference: [validation methodology](testing.md), [binary metadata](binary-reference.md), [R140 EACCES correction](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-krn/review/r140/README.md).


## R142/R143 update — 24 December 2026

- R142: 64 physical triangles above an independently generated 1/16-pixel edge oracle; 262,144 pixel comparisons, zero mismatches. The subpixel capability remains gated until the API contract is qualified.
- R143: native BGRA COLOR fills with alpha 71/199; 8,192 exact external pixels, depth unchanged, no CPU raster/copy fallback in the test.
- DDX A/B: ordinary X pixmap exports at depth 24 and 32 recovered via a bounded private GEM path. EGL pbuffer tests with both corrections checked 20,480 pixels across five cases, including independent read/draw surfaces.
- Official `dEQP-GLES2.functional.prerequisite.read_pixels` passed in the R143 private pbuffer profile. Four shader cases and the triangle case failed; failures are retained. Across R140–R143, 32 unique names have observations (24 latest historical pass, 7 fail, 1 not supported); 17,133 of the 17,165 official names have not run. This is not one revision's conformance report.

VTF is planned for a later Part 2. Native Wayland, GL 2.1 exposure, complete EGL/GLX desktop behavior, suspension/hibernation and full CTS remain pending.

## Interpreting capability limits as contracts

Advertised API limits define what applications may use and therefore constrain the implementation. A hardware resource bound, a current kernel admission limit, a compiler's internal storage budget and the minimum required by an API version are not interchangeable. For instance, a shader frontend can expose an attribute count while an unsolved vertex-fetch combination still fails the renderer. Increasing a reported limit without extending and validating the associated operation broadens unsupported behavior.

Test each combination through the actual public entry point, verify the selected native execution path, and check expected results and error conditions. Report the observed software configuration's advertised values separately from the hardware's theoretical capabilities. The prior R140/R143 scoped CTS results remain historical measurements of those builds; they do not certify the new public documentation or host field lab.
