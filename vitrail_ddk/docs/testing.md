# Validation and performance

See the [R140 physical regression and conformance audit](conformance.md) for measured limits, observed stability and remaining CTS gates.

## Evidence ladder

| Level | Establishes | Does not establish |
|---|---|---|
| Source | code and intended contract | build, correctness |
| Host | arithmetic, encoding, boundaries | SGX execution |
| i386/QEMU | 32-bit ABI and software callbacks | GPU execution |
| Physical fixture | real native receipts and pixels for one case | general conformance |
| Physical window | actual visible output | app usability or sustained FPS |
| Real workload | measured interaction and stability | all other workloads |

Use whole-frame comparison, specified tolerance, exact counts, quiet exterior regions, depth/stencil oracles, source immutability, fences, no CPU fallback and clean teardown. Renderer strings alone are not hardware evidence. Cache and ownership negatives should prove refusal without issuing work. On uncertain GPU work stop and retain required memory, never increase timeouts as a workaround.

## Test source anchors

The driver tests directory includes historical and active fixtures. In R133:
- test_r131_native_scissor.c: historical host math, physically disproved.
- qualify_r131_native_scissor_gles2.c: actual API rectangle cases.
- qualify_r131_projective_scissor_gles2.c: variable-W differential reference.
- test_r132_scissor_resolve.c: actual admission and rectangle oracle.
- R133 frontend scissor callback reproduction and regression under r133-evidence.
- Further retained shader, PDS, texture, texture precision, 2D, EGL and native scene fixtures appear in the matching revision's source tree and evidence.

## Application/game checks

Use an isolated browser profile, public URLs without login, and a matched known-good localhost WebGL control. Distinguish DNS/TLS, script resource loading, application initialization, native draw and visible UI. For Discord, blank content without publication error does not prove app usability. Do not expose cookies, tokens, private conversations or account logs in diagnostics. Testing gameplay means real input and visible corresponding scene changes, not menu animation or a completed draw.

Track CPU draw setup, scene count, submission and retirement latency, 2D bandwidth, memory pressure, presentation and FPS separately. R133 native scenes in its lab were approximately 164.5–299.8 ms; this is **not a general FPS benchmark**. The full-frame scratch pre-copy plus partial resolve has an explicitly measurable bandwidth cost. Optimize only with equivalent physical output and unchanged safety constraints.

## Safe experiment workflow

Confirm boot/kernel, module BuildID and SHA, runtime, GPU revision/render node, recovery entry, power and disk. Use one GPU executor, one isolated workload. Keep previous known-good tree and runtime. Save full source, changed patch, build log, test parameters and raw evidence; record host/QEMU/physical distinction and next action. Run prior physical reference after meaningful changes and stop on the first uncertain/corrupt output.

## Reproducible evidence and regression construction

For each physical test preserve the exact paired userspace and module identities, target PCI/core revision, command or API workload, initial buffer bytes, expected values, actual output and retirement/error records. Host fixtures verify arithmetic and validation; target i386/QEMU verifies executable/ABI behavior; only a run on the corresponding silicon with matched output constitutes physical evidence. These labels remain attached to the case rather than to the project as a whole.

Construct independent expected pixels from source-level arithmetic where possible, using a declared tolerance where the API permits variation. Include untouched regions and padding as sentinels to catch writes outside the desired operation. When comparing performance, use the same resolution, content, state and observation boundaries before and after; a scene counter is not a frame counter. A measured render-time improvement tells only part of the story if the application still stalls in host preparation, resource synchronization or consumer presentation.

Official Piglit and dEQP results should retain named PASS, FAIL, NOT_SUPPORTED and unrun cases. A selected set must not be converted to a complete conformance statement. A host implementation check of a texture codec is not the corresponding GLES CTS case, and a native draw whose output differs remains a failure despite successful retirement.
