# R139 — userspace memory transport and reuse fixture

This is a progressive release of actual Vitrail Gallium source, not a standalone
Mesa build or a stable kernel ABI. It contains no video decoder, firmware or
compiled runtime. The source and fixture retain their original MIT declarations.

- [Userspace kernel memory transport](vitrail_linux_memory.c): the exact R139
  implementation (SHA-256 6185e86c5debf1ef0968ac202b5c23a66119c36f21b5417937d5d1bf355d99cc).
  It depends on the matching Vitrail and DRM/UAPI headers, Mesa build system,
  and paired kernel. It does not bypass ownership or lifetime checks.
- [Diagnostic patch](R139-stage-copy-diagnostic.patch): logging-only change.
  The original diff had local file paths; only those two path headers have
  been normalized to repository-relative paths.
- [GLES2 reuse fixture](qualify_r139_scissor_sample_reuse_gles2.c): exact MIT
  source of the test that exposed the refusal and later passed with
  [R140 kernel correction](../../../vitrail-krn/review/r140/README.md).
  The test must not be run as root.

## Reproduce the test

Build within a fully paired Mesa/Vitrail environment. The fixture uses the
ordinary EGL and GLES2 entry points. For the physically tested path, run
the i386 fixture with arguments `1 1 1` and the environment
`REMESA_CONFIRM_R139_TWO_R_GLES2=YES` only after the native rendering
configuration, recovery boot and matching kernel module have been verified.
The fixture's readback compares pixels; it is not a software renderer.

Before R140, the first scissor draw and sampled image succeeded, but the
second render-target reuse was rejected by the typed stage copy with EACCES.
R140 corrected the kernel-side idle cached mapping lifetime. The unchanged
R139 fixture then passed on SGX535: 528,384 exact pixel comparisons, three
native scenes and four GPU 2D copies, zero CPU copies. The renderer string
alone is not the evidence; the physical receipts, kernel reclamation log
and pixel oracle establish this bounded case.

The test does not establish complete OpenGL ES 2.0 conformance, application
usability, or a general compatibility guarantee. Read the
[DDK reference](../../../vitrail_ddk/docs/README.md) for scope and recovery.
