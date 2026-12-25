# Vitrail datasheet: Menlow / Poulsbo / PowerVR SGX535

**Project engineering reference**, revision 1, 25 December 2026.
Not a manufacturer-issued electrical datasheet, full register map or ISA specification. Do not treat unknown fields or board wiring as established.

## Reference platform

| Item | Identification |
| --- | --- |
| CPU | Intel Atom Z520, IA-32, 1.33 GHz, HT |
| Chipset | Intel System Controller Hub US15W (Poulsbo) |
| Graphics | Intel GMA 500, PowerVR SGX535 revision 121 |
| Graphics PCI function | 8086:8108, 00:02.0 on reference device |
| Observed core ID | 0x01130000 |
| Observed core revision value | 0x00010201 |
| Reference board | Dell Inspiron Mini 12, observed 1 GiB RAM / 1280 x 800 panel |
| Other experimental target | Sony VAIO P, confirm its exact board and revision |

~~~mermaid
flowchart TD
 CPU[Atom Z5xx] <-->|Front-side bus| SCH[Intel US15W SCH]
 SCH <--> RAM[Platform memory]
 SCH --> GPU[SGX535 graphics]
 GPU --> G2[2D]
 GPU --> G3[3D]
 SCH --> V[MSVDX video]
 SCH --> D[Display / LVDS]
 SCH --> IO[USB, PCIe, audio, SDIO, storage]
 BAT[Battery / charger] --> EC[EC and board power]
 EC --> SCH
~~~

The diagram is a logical decomposition, not a board-level electrical schematic. Graphics, video and display are distinct domains; do not assume arbitrary programming access to all internal processors.

## CPU-visible register windows

The pinned public Linux [psb_drv.h](https://github.com/torvalds/linux/blob/2c85ebc57b3e1817b6ce1a6b703928e113a90442/drivers/gpu/drm/gma500/psb_drv.h) and [psb_reg.h](https://github.com/torvalds/linux/blob/2c85ebc57b3e1817b6ce1a6b703928e113a90442/drivers/gpu/drm/gma500/psb_reg.h) document Poulsbo BAR0 + 0x40000, SGX window 0x8000; the 2D slave port is relative offset 0x4000. A mapped window is not proof every aligned location is safe or implemented.

| SGX-relative register | Offset / role |
| --- | --- |
| Core identity | 0x0010 |
| Core revision | 0x0014 |
| Clock-gate control | 0x0000 |
| Soft reset | 0x0080 |
| 2D blit status | 0x0E04 |
| USE code base registers | 16 entries from 0x0A0C, stride 4 |
| PDS execution base | 0x0AB8 |

These facts are specific to the public header/target reference. Initialization, clock and reset programming must be owned by a qualified kernel. No arbitrary MMIO is performed by the public source tests.

## Functional blocks

| Unit | Input | Logical function | Result |
| --- | --- | --- | --- |
| VDM | Geometry descriptor | Draw dispatch | Vertex work |
| PDS | Data/task descriptor | Move stage inputs and dispatch | Shader task |
| USSE | Native instructions, registers | Programmable execution | Vertex/fragment result |
| MTE | Transformed geometry | Clip and assemble primitives | Tile-ready geometry |
| TA | Primitive/scene descriptors | Organize tile lists | Parameter data |
| DPM | Parameter storage | Manage scene storage | Pages/state |
| ISP | Tile geometry, depth/stencil state | Coverage and visibility | Fragment work |
| Texture sampling | Resource and coordinate state | Fetch texels | Shader input |
| PBE | Fragment output and target layout | Store pixels | Target memory |
| MMU/GTT | Address and mappings | Translate/protect memory | Transactions |
| 2D | Surface and rectangle descriptions | Copy/fill | Destination storage |
| Display | Mode and framebuffer | Scanout | Panel/output |

Further: [native pipeline](../../vitrail-3D/beta-core/docs/03-native-pipeline.md), [public 2D fields](../../vitrail-2d/beta-core/docs/02-command-datasheet.md). Complete public USSE/PDS ISA and hardware scene grammar remain incomplete.

## Primary literature

- Intel [Atom Z5xx datasheet](https://www.intel.com/content/dam/www/public/us/en/documents/datasheets/atom-z540-z530-z520-z510-z500-45-nm-technology-datasheet.pdf), document 319535.
- Intel SCH datasheet **319537**, specification update **319538**, US15WP/US15WPT addendum **321422**. Document identifiers corroborated by Intel's [processor addendum](https://www.intel.com/content/dam/www/public/us/en/documents/datasheets/atom-z5xx-datasheet-spec-update-addendum.pdf). Vendor documents are linked/identified, not redistributed here.
- Imagination [PowerVR tile-based rendering explanation](https://blog.imaginationtech.com/a-look-at-the-powervr-graphics-architecture-tile-based-rendering/). Later-generation numeric examples are not automatically true of SGX535.
- Linux [DRM UAPI](https://docs.kernel.org/gpu/drm-uapi.html), [KMS](https://docs.kernel.org/gpu/drm-kms.html), [DMA-BUF](https://docs.kernel.org/driver-api/dma-buf.html).
- Mesa [Gallium](https://docs.mesa3d.org/gallium/index.html), [NIR](https://docs.mesa3d.org/nir/index.html).
