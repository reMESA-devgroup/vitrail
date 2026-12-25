# Board, installation and power

## Lifecycle recovery and fault isolation

The operating system owns the chipset's enumerated resources. A native driver may hold different internal power/engine states but must coordinate them under one owner. A suspend operation changes the availability of those resources and may invalidate cached device state. New submissions should stop before drain, interrupt synchronization and power transition. Resume demands that the expected mappings and visibility be restored before issuing work. The presence of a supported ACPI state does not establish that these transitions preserve rendering or video correctness on a particular machine.

Handle each observed failure in its original context: no device access, access refused, work issued with known error, or possible ongoing DMA. A chipset freeze historically observed during video development motivates careful ownership and quiescence; it is not evidence of a particular internal processor's undocumented responsibilities. The stock boot remains the recovery boundary. See [Poulsbo platform](platform-poulsbo.md), [kernel execution](kernel-execution.md), and [bring-up](bringup-manual.md).

[Primary domain reference](https://www.mouser.com/pdfdocs/82US15Wdatasheet.pdf) · [Domain implementation background](platform-poulsbo.md) · [Evidence and source methodology](operation-methodology.md) · [Interactive hardware atlas](assets/hardware/index.html)

<a id="op-cpu"></a>
## Atom CPU and FSB
**Operation ID:** `cpu` · **Units:** CPU → BUS → MMU

The Atom constructs driver commands, owns Linux state and shares DDR2 bandwidth with integrated engines through the SCH. Host optimization can dominate submission costs; CPU instruction throughput is distinct from SGX shader speed.

**Architecture reference:** [platform-poulsbo.md](platform-poulsbo.md).

**Worked example:** A nominal 1.33 GHz core has a cycle interval of ~0.75 ns; 1 ms corresponds to 1.33 million cycles at that frequency before scheduling effects. Frequency alone is not performance.

**Verification strategy:** Record measured frequency, CPU time and stage wall time on the exact target when evaluating clearing/locking changes; avoid attributing whole ioctl duration to raster.

**Evidence scope:** Intel SCH public topology; exact device measured.

<a id="op-ddr"></a>
## DDR2 shared memory controller
**Operation ID:** `ddr` · **Units:** BUS → MMU → DPM → DISPLAY

The SCH memory controller services CPU, graphics, video and display data. Logical image traffic and actual transferred bandwidth differ because of caches, alignment, contention and burst behavior.

**Architecture reference:** [platform-poulsbo.md](platform-poulsbo.md).

**Worked example:** One 1280×800 RGBA8 frame is 4.096 MB; 60 full images/s represents 245.76 MB/s of logical reads before any renderer writes or copy overhead.

**Verification strategy:** Measure matching workload, affected bytes, elapsed time and stage ownership rather than treating theoretical DDR rate as attained application bandwidth.

**Evidence scope:** Intel SCH public topology.

<a id="op-pci"></a>
## PCIe, PCI function and BAR ownership
**Operation ID:** `pci` · **Units:** BUS → DRM → MMU

PCI enumeration identifies the bound function and exposed resources; internal units are not necessarily independent PCI functions. Kernel GMA500 retains the one owning function and provides evaluated access to internal blocks.

**Architecture reference:** [public-registers.md](public-registers.md).

**Worked example:** The public Poulsbo SGX control window lies inside BAR0 at offset 0x40000 with span 0x8000. It is not a physical RAM image or a blanket right to all offsets.

**Verification strategy:** Compare read-only PCI identity and mapped-resource bounds to the exact public source; verify one driver owner and never infer safe register access just from the aperture size.

**Evidence scope:** Public topology and physical identity.

<a id="op-pata"></a>
## PATA storage and I/O
**Operation ID:** `pata` · **Units:** BUS → CPU

PATA is an SCH storage interface distinct from GPU memory. Storage delays can dominate loading/builds and hibernation; they do not measure SGX throughput. Board-specific routing and actual drive capability require observed evidence.

**Architecture reference:** [platform-poulsbo.md](platform-poulsbo.md).

**Worked example:** Reading a 60 MiB file at a hypothetical 10 MiB/s takes 6 s before decompression, not a GPU rendering benchmark.

**Verification strategy:** Use read-only drive/interface inventory and measured file I/O; do not assume every board exposes the same connector or transfer mode.

**Evidence scope:** SCH datasheet describes interface.

<a id="op-usb"></a>
## USB, SDIO and peripherals
**Operation ID:** `usb` · **Units:** BUS → CPU

USB, SDIO and other peripherals are platform I/O exposed through their own controllers or board connections. An SCH interface capability does not prove a board populated the corresponding connector.

**Architecture reference:** [board-comparison.md](board-comparison.md).

**Worked example:** Two devices attached to one hub may share upstream bandwidth; 480 Mb/s signaling is not a guaranteed application file-transfer rate.

**Verification strategy:** Confirm controller and enumeration for the particular board, then test devices and resume separately. Keep undocumented board routing labeled as unknown.

**Evidence scope:** Public interfaces; exact board routing unknown.

<a id="op-audio"></a>
## HD Audio
**Operation ID:** `audio` · **Units:** BUS → CPU → DISPLAY

Audio and video presentation follow different producers and clocks. The decoder may retire a frame before its display timestamp; drift and latency must be measured at the consumer.

**Architecture reference:** [msvdx.md](msvdx.md).

**Worked example:** A 30 FPS nominal frame duration is 33.33 ms; a 64 ms audio/video drift spans nearly two frame intervals. That does not assign cause to decoder or display alone.

**Verification strategy:** Compare PTS with observed display and audio timing over a sustained workload; log dropped/repeated frames rather than interpreting decoder count as perfect sync.

**Evidence scope:** Public interface, legacy video scoped timing.

<a id="op-ec"></a>
## LPC, SMBus, EC, RTC and power
**Operation ID:** `ec` · **Units:** POWER → BUS → CPU

LPC, SMBus, EC and RTC are platform-management domains. Intel documents a dedicated CMC chipset-microcode domain; the project reports an Intel 8051 core identification, not independently confirmed by the cited public datasheet. This domain is managed as a chipset-management controller, it is not a general graphics/compute processor and Vitrail must never expose it for arbitrary programming. Board EC routing remains separate and must not be inferred.

**Architecture reference:** [platform-poulsbo.md](platform-poulsbo.md).

**Worked example:** A battery-present ACPI property conveys logical state, not a cell pinout or safe register-write operation. MCU identification does not prove host programming access.

**Verification strategy:** Use public platform documentation and read-only observed ACPI/PCI data, preserve normal power-management ownership and do not issue undocumented controller commands.

**Evidence scope:** Public logical interfaces, board routing gap.

<a id="op-power"></a>
## Runtime power, clocks and engine ownership
**Operation ID:** `power` · **Units:** POWER → DRM → MSVDX → TA

Power-state changes require engine ownership, stopping new jobs, resolving issued work, disabling/synchronizing owned interrupts and safe release. Display, SGX and MSVDX may have distinct state; no generic reset sequence is established.

**Architecture reference:** [kernel-execution.md](kernel-execution.md).

**Worked example:** If a video writer remains pending when graphics is idle, zero active graphics jobs cannot authorize powering down a shared domain used by the writer.

**Verification strategy:** Test defined lifecycle under one owner, with active display and decode/reference lifetimes retained. Keep undocumented CMC operations entirely out of the programmable path.

**Evidence scope:** Open sequencing partial.

<a id="op-s3"></a>
## Suspend to RAM
**Operation ID:** `s3` · **Units:** POWER → DRM → FENCE → DISPLAY

Suspend-to-RAM preserves system memory logically while device-local state may be lost. Stop submissions, drain known work, restore device and mapping state on resume, then requalify rendering/consumer path.

**Architecture reference:** [bringup-manual.md](bringup-manual.md).

**Worked example:** If context generation was 17 before suspend, a resumed driver must reject stale receipt 17 once it establishes a new generation 18. Exact mechanism is design-specific.

**Verification strategy:** Check ACPI state presence separately from waking, stable screen, post-resume native pixels and retained resource behavior. Do not claim success from listing S3.

**Evidence scope:** Available S3 state is not successful test.

<a id="op-s4"></a>
## Hibernation / suspend to disk
**Operation ID:** `s4` · **Units:** POWER → CPU → DRM

Hibernation writes a memory image and later restores operating-system state across a boot boundary; device state, DMA translations and pending receipts are not automatically restored from that image.

**Architecture reference:** [bringup-manual.md](bringup-manual.md).

**Worked example:** A nominal 1 GiB RAM target may need substantially sized persistent storage for the image depending on compression and active pages; a swapfile without correctly configured resume does not establish success.

**Verification strategy:** Verify actual resume configuration and adequate storage, preserve recovery boot, then test display/render and synchronization after confirmed restore. No physical S4 qualification is established.

**Evidence scope:** Not qualified; resume configuration gap.

<a id="op-install"></a>
## Install, build and ABI pairing
**Operation ID:** `install` · **Units:** CPU → DRM → MMU

A paired runtime requires target userspace ABI and kernel module identity: architecture, ABI symbols, loader dependencies, headers and matching runtime libraries. New DKMS build is not automatically a separate safe boot entry.

**Architecture reference:** [build.md](build.md).

**Worked example:** A Debian 12 i386 glibc 2.36 runtime cannot load a dependency requiring GLIBC_2.41; a module compiled for another kernel's version string may also be refused.

**Verification strategy:** Verify actual required symbol versions, vermagic and CRCs, then install/rollback on the correct tester hardware. Host/QEMU loader pass does not equal physical VAIO validation.

**Evidence scope:** 6.1 candidate symbol checks, VAIO physical pending.

<a id="op-diagnostic"></a>
## Evidence and debugging
**Operation ID:** `diagnostic` · **Units:** DRM → FENCE → DISPLAY

Work backwards from the first missing guarantee: visible output, consumer import, publication, real retirement, issue, native admission, resource validation, API state. A matching failure signature localizes a boundary without proving root cause.

**Architecture reference:** [errors.md](errors.md).

**Worked example:** Correct offscreen pixel hash with a blank window narrows the fault to sharing/presentation rather than automatically blaming USSE.

**Verification strategy:** Retain exact revision, first error, command/receipt and target sentinel; change one variable and reproduce the same observation. Do not remove safety validation to hide errors.

**Evidence scope:** Observed R140/R143 and earlier failures.

<a id="op-errata"></a>
## Errata and limitations
**Operation ID:** `errata` · **Units:** POWER → MMU → DRM → ISP

A hardware erratum is associated with an exact silicon revision and documented consequence/workaround; an observed driver bug is not automatically a hardware erratum. Keep numerical fields tied to licensed evidence.

**Architecture reference:** [performance-and-errata.md](performance-and-errata.md).

**Worked example:** R131's physical result altered 1,049 exterior pixels. That is observed renderer-path failure evidence, not by itself proof of defective ISP silicon.

**Verification strategy:** Record target/revision, expected versus actual bytes, source for any named erratum, workaround and matching regression. Unknown silicon causes remain hypotheses.

**Evidence scope:** R131 scissor and R140 vmap are implementation issues.

<a id="op-conformance"></a>
## CTS, regression and physical performance
**Operation ID:** `conformance` · **Units:** API → USSE → TA → ISP → PBE

Official conformance aggregates actual named test cases, not general host check counts. A scoped pass can justify a narrow route but advertised capabilities require all relevant API obligations and exact build identity.

**Architecture reference:** [conformance.md](conformance.md).

**Worked example:** If a selection has 24 PASS, 7 FAIL and 1 NOT_SUPPORTED, its 32 named outcomes cannot be extrapolated to the unrun thousands of official tests.

**Verification strategy:** Preserve individual PASS/FAIL/NOT_SUPPORTED/not-run logs, conformance version and physical context. Report broad CTS separately from host arithmetic and application tests.

**Evidence scope:** 32 historical unique cases; no full conformance.
