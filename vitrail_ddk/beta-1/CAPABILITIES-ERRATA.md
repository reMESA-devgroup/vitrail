# Vitrail datasheet: capabilities, limitations and qualification

Observations concern selected tests of the private SGX535 rev121 Mini 12 stack. This source selection is not the exact installable runtime and does not certify conformance.

| Feature | Status |
| --- | --- |
| Native triangles and RGB interpolation | Selected physical cases passed |
| Color/depth clear, scissor, viewport | Selected physical cases passed |
| 2D copy/fill | Selected physical cases passed |
| Pbuffer / DRI3 | Selected physical cases passed |
| Depth, stencil, blend, textures, mip and cube | Selected physical cases, not complete state/format coverage |
| GLES2 | Context observed; full conformity not established |
| Desktop GL | Observed 1.3 compatibility; 2.1 not established complete |
| WebGL 1.0 | Selected physical reference case passed, not total suite |
| Vulkan | Experimental research; usable ICD not established |
| PVRTC | Payload checks only; native sampling not established |
| Vertex texture fetch | Not exposed |
| Native Wayland desktop | Not continuously demonstrated |
| Suspend, resume, hibernation | Separate chipset qualification; not established here |

Observed R140/WebGL context limits: max 2D texture 2048, cubemap 256,
vertex attributes 9, fragment samplers 8, varying vectors 8, vertex uniforms
128 vectors, fragment uniforms 16 vectors, vertex samplers 0. These are
software/context observations, not maximum silicon capabilities.

## Experimental errata and constraints

- Direct bounded 2D copy/fill profile refuses width or height eight.
- Concurrent 2D/3D has encountered refusal by ownership checks; preserve isolation.
- Some fragment inputs and combinations remain unsupported.
- Submission, hardware retirement and observable presentation are distinct.
- Hibernation and suspend need dedicated safe recovery and validation.

Use [the build and qualification guide](../../vitrail-3D/beta-core/docs/06-build-and-validation.md). Report PASS, FAIL, NOT_SUPPORTED and NOT_RUN individually.
