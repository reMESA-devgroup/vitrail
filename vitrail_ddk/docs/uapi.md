# DRM/UAPI and resource lifetime

The reMESA private UAPI is experimental and versioned, not the upstream DRM ABI. Read both the exact userspace header under tree/src/gallium/drivers/vitrail/include/remesa and the matching kernel header/registration. Some header comments refer to historical lab-only interfaces. A declared macro is not proof that an operation is currently registered, unprivileged or safe for general use.

## Actual source definitions (R133)

| Header | DRM command offset | Version and role |
|---|---:|---|
| native_uapi.h | 1 | v1 small diagnostic native draw envelope |
| memory_uapi.h | 2 | v2 per-file GEM-backed IDs, 64 backing slots, 6-bit slot and generation, 4096-byte transfer |
| retained_uapi.h | 3 | v1/v2 historical retained request, 10 roles, 264 command bytes |
| twod_copy_uapi.h | 7 | v1 typed copy; source/dest IDs, bounds, pitch, cookie, stages, retained, error |
| matrix_submit_uapi.h | 17 | v1 typed matrix/scene request |
| render_context_uapi.h | 22 | v1 query/create/destroy software file context |
| render_bind_uapi.h | 23 | v1 add/query/remove software registry, 16 slots, 64 MiB per declared binding |
| render_scene_uapi.h | 26 | generic/matrix scene profiles carried by texture-session request; prepare-only profiles are diagnostics |

These are offset macros, not MMIO addresses or standalone ioctl numbers. Use the exact C struct, DRM_IOCTL_REMESA_* macro and registered handler. Do not pass guessed pointers, VAs, PFNs, or completion values; response/reserved fields must start zero where documented. The R127–R133 kernel and mirrored UAPI are unchanged.

## Lifetime

```mermaid
flowchart LR
 A[Allocate] --> B[File-owned handle]
 B --> C[Typed binding]
 C --> D[Prepare and validate]
 D --> E[Submit]
 E --> F[Hardware completion]
 F --> R[Retire]
 R --> P[Publish / reuse]
 E --> U[Uncertain]
 U --> Q[Retain ownership / fail context]
```

The context identity, object handle/ID/generation, bounded byte range, mapping, pin and lease are distinct objects of verification. Kernel validation is independent of frontend admission. Do not free hardware-visible memory merely because an ioctl returned or a deadline expired. For typed 2D copy, only the documented error/stage/retained outcome and independently checked pixels prove the tested result. PREPARED, STARTED, COMPLETE, VISIBLE and RETIRED are separate receipt stages.

The relevant source includes vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c, remesa_scene_service.c, remesa_scene_backend_abi.c and remesa_sequence.c. Audit the exact handler and privilege gate; do not treat historical lab interfaces as stable API.

For future UAPI work: define structure alignment and bounds, version rejection, role/ownership, per-client isolation, negative tests, retirement and recovery. A stable public UAPI is a separate review, not a byproduct of experimental hardware success.

## Why versioned metadata and native command bytes remain separate

The userspace API boundary transmits handles, counts, offsets, roles and other structured metadata. A kernel implementation resolves the handles in the submitting file's namespace and owns the actual memory mappings. The copied input must be fully initialized and not change during validation. Fixed-width integer fields and explicit reserved fields prevent accidental architecture-dependent layout changes; structure version and byte length must be checked before reading optional members.

A command parser that understands only the top-level count but not the executable record grammar cannot establish safe native memory access. An independently validated backend must either construct the command from typed records in the kernel or verify every admitted executable record against ownership, extents and target-specific restrictions. Protect all arithmetic involving counts and offsets from overflow. The historical scene metadata example documents one versioned software format but grants no general raw-submit interface. See [binary metadata](binary-reference.md) and [kernel execution](kernel-execution.md).
