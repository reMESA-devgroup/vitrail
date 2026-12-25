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

## Platform constraints for an independent driver

The Atom's FSB links the CPU to the system controller hub; the integrated graphics and video engines and memory controller are inside that platform domain. Device enumeration describes visible PCI functions and their resources, not every internal silicon processor. A GPU address inside its assigned aperture also differs from the PCI BAR that exposes control registers. The stock kernel can map a control aperture without implementing a complete native rendering interface.

The upstream [Linux v5.10 gma500 platform header](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_drv.h) and its device initialization provide a public starting point for resource ownership. The Poulsbo SGX MMIO window is described as BAR0-relative 0x40000 with size 0x8000, or 32 KiB; it does not follow that every aligned address in those 32 KiB is safe to read. Some register access has side effects, and writing or acknowledging an unknown register may corrupt state. An independent driver uses supported symbolic fields under one owner and never performs blind register writes.

The platform's memory bandwidth and capacity are shared by CPU data, graphics parameter storage, textures, render targets, decode references, display reads and I/O. A 1280 × 800 32-bpp surface alone is approximately 3.91 MiB; three color buffers plus a same-size depth buffer require about 15.63 MiB before all other allocations. A device does not need discrete VRAM to have substantial memory pressure or contention. Preserve physical mappings, reserve space for the active display, and make resource-pressure decisions using actual accounting rather than a nominal maximum image size.

## Power state, resume and chipset ownership

The display controller, SGX and MSVDX have different work and state. The software should stop new submissions first, resolve work already issued, synchronize interrupts, establish that relevant DMA has ceased and only then release memory or mappings. A suspend path may retain object metadata for restoration while invalidating old execution receipts. Resume requires restoration of the platform-specific clock, mapping, cache and device state, and a new known-good rendering and display validation. Hibernation adds a reboot boundary: the saved memory image does not imply that device-local state or DMA context persists.

The Dell and Sony board illustrations are logical, interactive maps of documented subsystems and observed board layouts, not electrical schematics. Board-specific connectors, actual battery configuration, display routing and BIOS power behavior require direct model-specific evidence. [Board comparison](board-comparison.md) presents these boundaries; [kernel execution](kernel-execution.md) describes how to bind device and memory lifecycle together.

## Chipset management and video microprocessor are different domains

Intel’s public [Intel SCH datasheet, §2.17/Table 3 and §5.3/Table 10 Note 3](https://www.mouser.com/pdfdocs/82US15Wdatasheet.pdf#page=46) documents a chipset-microcode (CMC) domain and its boot-time memory arrangement; the document does not identify the controller's ISA. The project reports an Intel 8051 core for CMC, but that ISA identification is not independently confirmed by the cited public document. CMC is treated exclusively as chipset-management infrastructure. Vitrail must never expose it for arbitrary programming, compute tasks, raw access or unqualified firmware modification. Incorrect handling of chipset-management state may disrupt platform operation, including power and resume.

MSVDX includes the separately programmable MTX microprocessor used for video firmware and message processing. Programmability of MTX does not establish that every internal processor is accessible or reprogrammable from the Atom. PRISM-MTX is an experimental idea only: it would require exclusive video-block ownership, an independently qualified transport and execution model, safe retirement and verified restoration of video service. It confers no authority to access CMC. The earlier observed complete chipset freeze during video experiments makes conservative recovery and prohibiting undocumented access essential; the exact cross-domain failure mechanism remains unresolved.

<figure class="ddk-embed">
<iframe loading="lazy" title="Interactive Menlow board maps" src="assets/boards/index.html?embedded=1"></iframe>
<figcaption>Original approximate component maps, not electrical boardviews. <a href="assets/boards/index.html">Open standalone view</a>.</figcaption>
</figure>
