# reMESA Vitrail Beta 1.0 — SGX535 graphics source review

25 December 2026. Original source and development contracts for Intel GMA 500 / Poulsbo, PowerVR SGX535 rev121. The private experimental driver has rendered native images. The public tree is not the complete installable runtime.

## Developer manual (read in order)

1. [Hardware datasheet](../../vitrail_ddk/beta-1/SGX535-POULSBO-DATASHEET.md)
2. [Resources, ownership and memory](docs/01-memory-and-resources.md)
3. [API, vertex inputs and shader stages](docs/02-api-and-shaders.md)
4. [Scene generation, rasterization and output](docs/03-native-pipeline.md)
5. [Texture and render target operations](docs/04-textures-and-targets.md)
6. [Synchronization, display and errors](docs/05-synchronization-and-presentation.md)
7. [Build and qualification](docs/06-build-and-validation.md)
8. [2D engine and command records](../../vitrail-2d/beta-core/README.md)
9. [Capability and errata datasheet](../../vitrail_ddk/beta-1/CAPABILITIES-ERRATA.md)
10. [Public register event decoder](regs/README.md) and [native contract boundary](docs/07-native-contract-boundary.md)
11. [FIRE #3 RGB physical replay fixture](fixtures/fire3-rgb-0011/README.md) — original test source, historical framebuffer, inputs and offline verifier.
12. [R237–R241 NIR candidate normalization](compiler-candidate/README.md) — portable Mesa NIR helper and structural smoke test, not a native encoder.
13. [Historical PDS/USE relocation arithmetic](native-relocation/README.md) — checked native address and bitfield building block, pinned public GPLv2 references.
14. [Historical TA parameter-memory contract](historical-ta-memory/README.md) — two-buffer geometry, checked address alignment and explicit opaque-provider boundary.

The prior [independent driver handbook](../BUILDING-AN-SGX-DRIVER.md) and [DDK](../../vitrail_ddk/README.md) provide further context.

~~~sh
sh vitrail-3D/beta-core/check.sh
sh vitrail-2d/beta-core/check.sh
~~~

The scripts run portable source tests; GPU access is not performed. Sampler/view source files require matching Mesa development headers and are checked with the optional Gallium test script. Both adapter tests passed against the archived Mesa 25.2.0 build.

## Publication boundary

The semantic IR schema, shader candidate storage, resource and render-pass lifetimes, index bounds, framebuffer rectangles, texture transfer/lifetime reference, texture-view and sampler-state validation and checked copy geometry are provided. Prior public NIR/IR sources and USE/PDS register-field codec remain in the parent directory.

The full native USSE/PDS task encoders, VDM/TA/ISP/PBE packet producers and combined kernel are not included. Some inherited implementations have unresolved source history and depend on restricted or excluded references. They must be independently re-established before a public source-only build can reproduce the full private rendering path. No proprietary firmware, binaries, performance research branches or chipset power changes are added here. See [source identities](SOURCE-IDENTITY.md).
