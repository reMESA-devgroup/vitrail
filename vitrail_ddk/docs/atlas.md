# Hardware operations atlas

<figure class="ddk-embed">
<iframe loading="lazy" title="Hardware operation atlas" src="assets/hardware/index.html"></iframe>
<figcaption>Hardware operation atlas · <a href="assets/hardware/index.html">Open standalone view</a></figcaption>
</figure>

[**Open the interactive Poulsbo / SGX535 hardware encyclopedia**](assets/hardware/index.html)

The main atlas maps 122 operation-level contracts across 22 functional units and nine domains. It includes all 551 desktop OpenGL 2.1 and 142 GLES2 core entry-point names (571 distinct identifiers), their Khronos signatures, conceptual operation-family cross references, source anchors, known problems and explicitly bounded qualification. This is not a statement that every API or hardware opcode is implemented. Explore unit ↔ operation ↔ API relations; switch to the interactive motherboard, compact metadata binary inspector, or scene, MSVDX, display and suspend state machines.

## Hardware-first reference

- [Compare the Mini 12 and VAIO P board layouts and battery/power domains](board-comparison.md)

- [3D geometry, rasterization and fixed state](ops-3d.md)
- [Texture, formats and sampling](ops-texture.md)
- [USSE and PDS dispatch](ops-shader.md)
- [VDM / TA / ISP / PBE / DPM controls](ops-tiles.md)
- [Resource memory, MMU, caches, DMA and synchronization](ops-memory.md)
- [2D and display integration](ops-2d.md)
- [MSVDX / MTX, VA-API and Overlay2](ops-video.md)
- [Board, install, power, diagnostics and errata](ops-platform.md)
- [Desktop compatibility state](ops-legacy.md)
- [Complete core API index](api-reference.md)

### Deep reference chapters

- [Public register fields, display and MMU](public-registers.md)
- [Memory formats and residency](memory-formats.md)
- [Independent driver bring-up and safe installation](bringup-manual.md)
- [Performance bottlenecks and errata ledger](performance-and-errata.md)

Full SGX535 hardware ISA, registers, command streams, exact bitfields, clocks, electrical board schematic and universal physical validation remain partially unavailable. The known software metadata layouts are distinguished from hardware formats. This manual is intended as an independent starting point, not an officially complete manufacturer's DDK.

## Secondary: upstream Mesa constellation

[**Open the 70,462-node Mesa source constellation**](assets/atlas/index.html)

The exact upstream Mesa 25.2.0 release archive was verified against [official SHA-256](https://docs.mesa3d.org/relnotes/25.2.0.html). The graph retains 104,862 relationships between files, directories and file-scoped macro names. These are upstream lexical relations, not hardware operations, Vitrail ownership or runtime call graphs. No private project files are included.

