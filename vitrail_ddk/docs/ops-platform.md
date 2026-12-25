# Board, installation and power

## Lifecycle recovery and fault isolation

The operating system owns the chipset's enumerated resources. A native driver may hold different internal power/engine states but must coordinate them under one owner. A suspend operation changes the availability of those resources and may invalidate cached device state. New submissions should stop before drain, interrupt synchronization and power transition. Resume demands that the expected mappings and visibility be restored before issuing work. The presence of a supported ACPI state does not establish that these transitions preserve rendering or video correctness on a particular machine.

Handle each observed failure in its original context: no device access, access refused, work issued with known error, or possible ongoing DMA. A chipset freeze historically observed during video development motivates careful ownership and quiescence; it is not evidence of a particular internal processor's undocumented responsibilities. The stock boot remains the recovery boundary. See [Poulsbo platform](platform-poulsbo.md), [kernel execution](kernel-execution.md), and [bring-up](bringup-manual.md).

[Source reference](https://www.mouser.com/pdfdocs/82US15Wdatasheet.pdf) · [Implementation and evidence](platform-poulsbo.md) · [Interactive hardware atlas](assets/hardware/index.html)

These entries describe operation-level contracts. The API and general architecture are documented separately from the bounded Vitrail implementation and actual SGX535 evidence. Hardware register/command bits are included only when already independently established; a software state name is not itself a hardware register.

## Atom CPU and FSB
**Operation ID:** `cpu` · **Units:** CPU → BUS → MMU

Construct command buffers and execute host-side compiler/state tracking; shared front-side bus and memory bandwidth matter. Measure CPU cost separately from GPU execution.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** Intel SCH public topology; exact device measured.

**Failure modes and oracle:** Slow submission, high CPU, paging. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## DDR2 shared memory controller
**Operation ID:** `ddr` · **Units:** BUS → MMU → DPM → DISPLAY

System memory is shared by CPU, SGX, decode, display and I/O; track throughput and residency; do not assume dedicated VRAM.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** Intel SCH public topology.

**Failure modes and oracle:** Contention, swapping, bus latency. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## PCIe, PCI function and BAR ownership
**Operation ID:** `pci` · **Units:** BUS → DRM → MMU

Enumerate device ID, revision and bound driver. Only one owner manages shared engine windows and safe PCI state.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** Public topology and physical identity.

**Failure modes and oracle:** Conflicting kernel modules, wrong BAR/revision. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## PATA storage and I/O
**Operation ID:** `pata` · **Units:** BUS → CPU

Storage supplies source/runtime and swap. Verify available disk and backups before staging, especially old drives.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** SCH datasheet describes interface.

**Failure modes and oracle:** I/O error, insufficient capacity, slow page-in. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## USB, SDIO and peripherals
**Operation ID:** `usb` · **Units:** BUS → CPU

Controller ports are platform interfaces; board population and topology must be established separately. Do not infer from generic SCH diagram.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** Public interfaces; exact board routing unknown.

**Failure modes and oracle:** Enumeration failure, USB wake issue. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## HD Audio
**Operation ID:** `audio` · **Units:** BUS → CPU → DISPLAY

Audio codec transport and PTS synchronization are separate from video plane; measure drift and dropped frames end-to-end.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** Public interface, legacy video scoped timing.

**Failure modes and oracle:** A/V sync drift, device route mismatch. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## LPC, SMBus, EC, RTC and power
**Operation ID:** `ec` · **Units:** POWER → BUS → CPU

Chipset management signals coordinate board-specific wake, clocks, sensors and firmware. Exact circuit/pinout requires verified schematic.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** Public logical interfaces, board routing gap.

**Failure modes and oracle:** AC/battery status stale, wrong wake source. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Runtime power, clocks and engine ownership
**Operation ID:** `power` · **Units:** POWER → DRM → MSVDX → TA

Coordinate idle/active and dependencies; do not assume display power enables independent video/3D block. No arbitrary register pokes.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** Open sequencing partial.

**Failure modes and oracle:** No response, global freeze, blank display. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Suspend to RAM
**Operation ID:** `s3` · **Units:** POWER → DRM → FENCE → DISPLAY

Quiesce outstanding jobs, retain memory as appropriate, restore mappings/interrupts and validate known post-resume scene and display.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** Available S3 state is not successful test.

**Failure modes and oracle:** Wake failure, stale GPU context, black display. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Hibernation / suspend to disk
**Operation ID:** `s4` · **Units:** POWER → CPU → DRM

Require suitable swap and verified resume configuration, preserve stock boot and filesystem; restore and retest graphics.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** Not qualified; resume configuration gap.

**Failure modes and oracle:** Lost image, cold boot, stale objects. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Install, build and ABI pairing
**Operation ID:** `install` · **Units:** CPU → DRM → MMU

Build exact 32-bit kernel/userspace pair, verify vermagic, imports, hashes and stock recovery; use private runtime first. No forced module or default boot replacement.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** 6.1 candidate symbol checks, VAIO physical pending.

**Failure modes and oracle:** Invalid module, symbol mismatch, ABI drift, wrong arch. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Evidence and debugging
**Operation ID:** `diagnostic` · **Units:** DRM → FENCE → DISPLAY

Collect first error, identity, packet version, context, receipt, expected pixels and present state; don't diagnose silicon from frontend refusal alone.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** Observed R140/R143 and earlier failures.

**Failure modes and oracle:** Failure cascade, false PASS, missing logs. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Errata and limitations
**Operation ID:** `errata` · **Units:** POWER → MMU → DRM → ISP

Document exact stepping and reproduction, expected vs observed, workaround and whether source/driver or silicon. Never generalize a software bug as hardware erratum.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** R131 scissor and R140 vmap are implementation issues.

**Failure modes and oracle:** False attribution, unsafe workaround. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## CTS, regression and physical performance
**Operation ID:** `conformance` · **Units:** API → USSE → TA → ISP → PBE

Run real Khronos suites with actual caps and exact candidate; log Pass/Fail/NotSupported/NotRun. Separate CPU and GPU timing, count copies.

**Implementation anchor:** Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.

**Evidence / limits:** 32 historical unique cases; no full conformance.

**Failure modes and oracle:** Incorrect claim, hidden fallback, cap inflation. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.
