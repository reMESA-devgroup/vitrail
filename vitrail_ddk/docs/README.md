# Vitrail 3D development kit

**Engineering reference • R133 reference baseline • R138 qualification update • 23 December 2026**

Vitrail is reMESA's experimental GPU driver for Intel GMA 500/Poulsbo (PowerVR SGX535). It integrates a Mesa 25.2.0-derived Gallium implementation with a paired DRM kernel module. We document the implementation, reproducible hardware tests, and development workflow rather than claim an official SGX DDK.

This manual is for developers and reviewers, not a stable installer or a conformance certificate. The MSVDX video decoder and MTX experiments belong to separate projects and provenance tracks. The manual describes the engineering reference, with source released in stages. It does not provide a standalone buildable driver.

## Documentation

- [Visual engineering flows](flows.md)

- [Qualification and hardware](status.md)
- [Architecture](architecture.md)
- [Build and recovery](build.md)
- [DRM/UAPI and resources](uapi.md)
- [USSE shader compiler](usse.md)
- [PDS and vertex transport](pds.md)
- [TA, ISP, PBE and command streams](pipeline.md)
- [Presentation, 2D and browser](presentation.md)
- [Registers and errata](registers.md)
- [Testing, performance and debugging](testing.md)
- [Building your own driver](ddk.md)
- [Release and documentation publishing](release.md)

Evidence levels: **source**, **host**, **i386/QEMU**, **physical**, **physical window/application**. A result may establish one level without establishing the next. Documentation is tied to the exact baseline, not future revisions.

- [Failure modes and safe recovery](errors.md)

The existing repository provenance and notices apply separately. The web interface and Atlas are maintained separately from this Markdown handbook.
