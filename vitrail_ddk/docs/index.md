# Vitrail 3D development kit

**Engineering reference • R140 reference baseline • R143 qualification update • 24 December 2026**

Vitrail is reMESA's experimental GPU driver for Intel GMA 500/Poulsbo (PowerVR SGX535). It integrates a Mesa 25.2.0-derived Gallium implementation with a paired DRM kernel module. We document the implementation, reproducible hardware tests, and development workflow rather than claim an official SGX DDK.

This manual is for developers and reviewers, not a stable installer or a conformance certificate. The MSVDX video decoder and MTX experiments belong to separate projects and provenance tracks. The manual describes the engineering reference, with source released in stages. It does not provide a standalone buildable driver.

## Hardware engineering encyclopedia

[**Explore the hardware atlas, operation catalog, motherboard, binary layouts and state machines**](assets/hardware/index.html)

- [Hardware operation reference and API index](atlas.md)
- [Secondary upstream Mesa constellation](assets/atlas/index.html)

## Hardware engineering reference

- [Poulsbo platform and motherboard data paths](platform-poulsbo.md)
- [Inside the GPU: TBDR](gpu-architecture.md)
- [Anatomy of a polygon from API to pixel](polygon-walkthrough.md)
- [GPU experimental evidence](gpu-experiments.md)

## Documentation

- [Public architecture atlas](atlas.md)
- [Command catalog](command-catalog.md)
- [MSVDX open reconstruction](msvdx.md)
- [Vitrail Burst / performance](burst.md)

- [Visual engineering flows](flows.md)

- [Qualification and hardware](status.md)
- [Architecture](architecture.md)
- [Build and recovery](build.md)
- [DRM/UAPI and resources](uapi.md)
- [USSE shader compiler](usse.md)
- [PDS and vertex transport](pds.md)
- [TA, ISP, PBE and command streams](pipeline.md)
- [Binary metadata reference](binary-reference.md)
- [R140 conformance and stability](conformance.md)
- [Presentation, 2D and browser](presentation.md)
- [Registers and errata](registers.md)
- [Testing, performance and debugging](testing.md)
- [Building your own driver](ddk.md)
- [Hands-on implementation lab with published C code](implementation-lab.md)
- [Draw: API to native pixels](draw.md)

Evidence levels: **source**, **host**, **i386/QEMU**, **physical**, **physical window/application**. A result may establish one level without establishing the next. Documentation is tied to the exact baseline, not future revisions.

- [Failure modes and safe recovery](errors.md)

The existing repository provenance and notices apply separately. The hardware atlas distinguishes conceptual operation contracts, source references, scoped physical evidence and open binary/ISA questions; the secondary Mesa dependency graph excludes private sources. Full hardware command and ISA documentation remains incomplete.
