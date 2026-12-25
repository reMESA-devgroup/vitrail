# Public register reference: chipset boundaries, display and MMU

For a runnable implementation of the public 4 KiB SGX MMU page-index and PTE subset, see [kernel execution and presentation](kernel-execution.md).

This chapter is derived from the public Linux v6.6 gma500 source, not the proprietary graphics DDK. It establishes source definitions, not an independently validated reset value, access mode or safe initialization sequence. The source is multi-platform: Poulsbo and later generations must not be conflated. No executable MMIO recipe is provided.

## Identifying register spaces

The public [psb_drv.h, Linux v6.6](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/gma500/psb_drv.h) identifies BAR resource indices and byte offsets for its Poulsbo mapping. The observed Mini GPU has PCI vendor/device 8086:8108 and SGX CORE_ID 0x01130000 / CORE_REV 0x00010201. The latter two are experimental observations, not a license to infer every stepping's register map.

| Public header definition | Meaning in source |
| --- | --- |
| VDC offset 0; size 0x80000 | display-controller mapping |
| SGX offset 0x40000; length 0x8000 | mapped SGX register window relative to chipset MMIO |
| GATT resource 2; GTT resource 3 | PCI resource indices, distinct from GPU addresses |
| PGETBL_CTL offset 0x2020 | public GTT control-register identification |
| PTE shift 12; PDE shift 22 | related software address decomposition definitions |
| PTE flags bits 0–3 | valid, write-only, read-only, cached respectively in source |

The GTT/display aperture and SGX MMU are related resource-management domains, not interchangeable page tables. Page-table definitions must be interpreted together with [gtt.c](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/gma500/gtt.c) and [mmu.c](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/gma500/mmu.c), with actual revision and owner. No unknown flags or page-entry address field widths are inferred here.

## Example: public display plane A control

Source: [Linux v6.6 psb_intel_reg.h](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/gma500/psb_intel_reg.h). Register name DSPACNTR, offset 0x70180, public field definitions below. Other bits and reset/access behavior are not claimed.

| Bits | Public source role |
| --- | --- |
| 31 | Plane enable |
| 30 | Gamma enable |
| 29:26 | Pixel-format enumeration |
| 25 | Stereo enable |
| 24 | Pipe selection |
| 22 | Source key enable |
| 20 | Line doubling |
| 18 | Stereo polarity |

The public pixel format selectors denote values 0x2 (8 bpp), 0x4 (15/16 bpp), 0x5 (16 bpp), 0x6 (32 bpp without alpha), and 0x7 (32 bpp). These are descriptions of the source constants, not a prescription to program a live display.

Other public offsets are PIPEACONF 0x70008 (pipe configuration, enable bit 31), DSPABASE 0x70184 (plane base/linear offset), DSPASTRIDE 0x70188, DSPASIZE 0x70190, and DSPASURF 0x7019c. Whether a particular family uses a base or surface register for the programmed address, and the exact update latch, must be established in device-specific mode code. See [psb_device.c](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/gma500/psb_device.c).

[Inspect these field ranges interactively](assets/hardware/index.html#binary) or read the [register and errata index](registers.md).

## Missing manufacturer-level coverage

| Unit | What is still missing |
| --- | --- |
| USSE | instruction word grammar, each opcode, operand bank/index, phase/predicate/modifier, exceptional numerical semantics |
| PDS | instruction encodings, data-store addresses, task/dispatch descriptors and termination |
| VDM, TA, ISP, PBE | binary stream field and opcode coverage, hardware state transitions, reset and access semantics |
| DPM | complete page/list format, limits, live availability and exhaustion/recovery sequencer |
| SGX MMU | full hardware entry format, cache/TLB invalidation contract and fault handling across revisions |
| MSVDX/MTX | exact original firmware ABI variation, LLDMA producer fields, independent physical H.264 path |
| Display/power | complete overlay retire/latch, clocks, power/reset sequences and suspend/resume across revisions |

An actual register entry in a manufacturer-grade manual needs access category, reset value, permitted values, side effects, dependencies, revision applicability and errata. Unknown is preferable to a guessed number. Read [binary metadata](binary-reference.md) for the explicitly versioned project-side layout.
