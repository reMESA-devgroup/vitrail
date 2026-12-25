# Poulsbo / Menlow: platform architecture

A logical map of Intel's US15W System Controller Hub with the Dell Inspiron Mini 12 as one implementation. This is **not** a PCB schematic, boardview, pinout or evidence that every optional interface is populated.

![Poulsbo platform data paths](assets/poulsbo-platform.svg)

[Explore the interactive motherboard](assets/hardware/index.html#board) · [Side-by-side Dell Mini 12 and Sony VAIO P board layouts](assets/boards/index.html).

The Atom Z5xx communicates with the controller through the front-side bus. The SCH integrates the memory controller, graphics, video and I/O. CPU allocations, scene parameters, texture reads, output pixels, video decode and display scanout compete for DDR2 bandwidth. The GPU is not a discrete PCIe card with dedicated VRAM.

| Domain | Documented SCH interface | Mini 12 role |
| --- | --- | --- |
| Processor | 400/533 MHz front-side bus | Atom Z520 or Z530, Linux and command construction |
| Memory | DDR2 400/533 | 1 GB in Dell's configuration, shared with integrated engines |
| Graphics/video | Integrated graphics and video | SGX535 rendering and separate MSVDX |
| Display | LVDS, SDVO, DDC | internal LCD; external routing is board-dependent |
| Storage | PATA | internal drive; exact cable/interposer is board-specific |
| Expansion | PCI Express x1 links | network/expansion devices; enumerate actual topology |
| USB | Host and optional client | external ports and internal peripherals |
| Card | SDIO/MMC | removable media or modules |
| Audio | Intel HD Audio | codec, speaker, headphone and microphone |
| Management | LPC, SMBus, GPIO, RTC | firmware, EC, sensors and power/wake management |

The display controller can scan out a completed buffer independently of shader execution. A 3D fence is not proof of LCD consumption, nor is a decoded NV12 surface proof that the overlay displayed it. Producer retirement, display ownership and release are separate events.

A PCI function may expose several engines. Establish ownership before accessing shared register windows or power state. Suspend/resume must restore clock and interrupt state, mappings and outstanding DMA lifetime. Availability of an ACPI wake state does not prove successful recovery.

## Primary sources

- [Intel SCH Datasheet 319537-003US](https://www.mouser.com/pdfdocs/82US15Wdatasheet.pdf), system block and signal interface chapters.
- [Dell Mini 12 Setup Guide](https://dl.dell.com/manuals/all-products/esuprt_laptop/esuprt_inspiron_laptop/inspiron-mini12_setup%20guide_en-us.pdf).
- [Dell service documentation](https://www.dell.com/support/product-details/en-us/product/inspiron-mini12/resources/manuals).

See [GPU architecture](gpu-architecture.md), [polygon data flow](polygon-walkthrough.md), [experiments](gpu-experiments.md) and [atlas](atlas.md).
