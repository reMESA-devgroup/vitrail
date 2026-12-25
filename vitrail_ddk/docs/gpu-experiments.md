# GPU experiments: evidence and engineering questions

Host encoder test, QEMU test, physical submission and visible application frame are distinct. A result is version-specific, not an API-wide conformance claim.

| Experiment | Actual evidence | Does not establish |
| --- | --- | --- |
| FIRE #3 | physical reference triangle and shader execution | arbitrary topology and ISA |
| R142 subpixel | 64 native triangles, 16 phases × four orientations, 262,144 exact pixel comparisons | native points/lines or full CTS |
| R143 BGRA clear | two native fills, alpha and depth oracle, 8,192 external pixels checked | arbitrary blended draw |
| R143 Xorg pbuffer | 20,480 exact pixel comparisons across read/draw targets, DRI3 exports and fences | full desktop acceleration |
| R143 GLES2 test | official prerequisite read-pixels case passed on SGX | Khronos conformance |
| Legacy MSVDX | hardware H.264 decoding, zero-CPU-copy Overlay2 route | independently reconstructed ABI or general VA-API support |
| Burst controller | host and i386 adaptive scheduler test | FPS/latency gain on physical GPU |
| Vulkan broker | host/i386 scene admission | enumerated Vulkan device or complete API |
| PRISM-MTX | separate research direction for idle-video auxiliary work | general-purpose offload performance |

For each trial record exact GPU revision, kernel/userspace pair, shader/resource inputs (when publishable), gates, hardware receipt, expected image, comparison extent, negative controls and recovery. Profile validation, submission, execution and retirement separately. GPU 2D transfer avoids CPU copies but still copies data. Suspension and hibernation need actual resume and post-resume rendering checks.

[Conformance](conformance.md) · [Testing](testing.md) · [Command catalog](command-catalog.md).
