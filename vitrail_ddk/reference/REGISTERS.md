---
title: SGX535 register reference
tags: [sgx535, register-map, mmio, mmu]
---
# SGX535 register reference

I separate registers relative to the SGX register window from platform PCI configuration, the display register window, and addresses in GPU memory. An offset in one space is not an absolute address in another.

> [!WARNING]
> The tables identify published fields, **not permitted user-mode writes**. Some register accesses depend on initialized clocks, power, engine state and ownership. A production driver must use a checked kernel allowlist and known sequencing. Do not use these tables for indiscriminate MMIO probing or raw writes.

## Register dictionary

The machine-readable [SGX535 register definitions](tables/sgx535-registers.csv) contain 617 numeric records: 71 apparent register-offset declarations, 544 field mask/shift declarations, and two constant declarations. The 617 numeric definitions were independently re-generated from the pinned historical GPLv2 [sgx535defs.h](https://github.com/openpvrsgx-devgroup/linux_openpvrsgx/blob/32658967d560ab3f0fa99de9a3411906593cb639/drivers/gpu/drm/pvrsgx/1.7.862890/pvr/services4/srvkm/hwdefs/sgx535defs.h), Git blob `66f216668a0b2f6c80e604d53b5683b821b3a1a0`, imported in 2013. This is validation of the documentation table, not a claim that it was used in earlier development.

The table preserves source line, definition name, value, and a longest-prefix register association for field names. A parent marked unresolved must be checked manually. It is not a complete register specification: expression macros, indexed fields, write-one-to-clear semantics, reset values, privilege, ordering and silicon-specific errata are outside this literal extraction.

The [Linux cross-check](tables/linux-v5.10-registers.csv) lists 42 literal PSB core register offsets from [psb_reg.h](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_reg.h); 26 have a same-name EUR counterpart, and all 26 have the same numeric value. This is an independently inspectable source comparison, not a hardware test. The sources and copyright notices are in [SOURCES.md](SOURCES.md).

## Selected SGX535 offsets

| Register / base | Offset relative to SGX window | Evidence | Role |
| --- | ---: | --- | --- |
| CLKGATECTL | 0x0000 | CROSS | Clock policy |
| CLKGATESTATUS | 0x0004 | PUB-535 | Clock status |
| CLKGATECTLOVR | 0x0008 | PUB-535 | Clock override |
| CORE_ID | 0x0010 | CROSS | Device core identifier |
| CORE_REVISION | 0x0014 | CROSS | Revision fields |
| SOFT_RESET | 0x0080 | CROSS | Unit reset; privileged driver sequencing only |
| EVENT_HOST_ENABLE2 | 0x0110 | CROSS | Secondary event mask |
| EVENT_HOST_CLEAR2 | 0x0114 | CROSS | Secondary event clearing |
| EVENT_STATUS2 | 0x0118 | CROSS | Secondary event status |
| EVENT_STATUS | 0x012c | CROSS | Event status |
| EVENT_HOST_ENABLE | 0x0130 | CROSS | Event enable |
| EVENT_HOST_CLEAR | 0x0134 | CROSS | Host event clear |
| USE_CODE_BASE0…15 | 0x0a0c…0x0a48 | PUB-LINUX | Sixteen code base registers, stride 4 |
| PDS_EXEC_BASE | 0x0ab8 | CROSS | PDS execution base |
| EVENT_KICKER | 0x0ac4 | CROSS | Event kicker address field |
| EVENT_KICK | 0x0ac8 | CROSS | Event kick control (not a safe standalone submission) |
| BIF_CTRL | 0x0c00 | CROSS | MMU/BIF control |
| BIF_INT_STAT | 0x0c04 | CROSS | Bus interface status |
| BIF_FAULT | 0x0c08 | CROSS | Fault information |
| BIF_DIR_LIST_BASE0 | 0x0c84 | CROSS | Directory list base |
| BIF_TWOD_REQ_BASE | 0x0c88 | CROSS | 2D requester addressing |
| BIF_3D_REQ_BASE | 0x0cac | CROSS | 3D requester addressing |
| 2D_BLIT_STATUS | 0x0e04 | CROSS | 2D engine status |
| 2D_SOCIF | 0x0e18 | CROSS | 2D interface |

The complete public field/mask inventory is in the CSV. I have not treated undocumented TA/ISP/PBE command words as MMIO register offsets. In particular, an ISP state word in a command packet is not necessarily a directly writable CPU register.

## Core identity fields

The SGX535 header defines CORE_ID configuration bits 15:0 and ID bits 31:16. CORE_REVISION has four 8-bit fields, from low to high: maintenance, minor, major and designer. My historical Mini 12 research recorded CORE_ID `0x01130000` and CORE_REVISION `0x00010201`: under those definitions, ID is `0x0113`, revision fields are major 1, minor 2, maintenance 1, designer 0. This is the rev121 profile. I do not generalize these values to a different device or chip revision.

## Platform register-window context

[psb_drv.h](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_drv.h) names the Poulsbo SGX window at platform offset `0x00040000`, size `0x8000`. The Moorestown SGX offset is different. Platform PCI IDs 8086:8108/8109 are listed by [psb_drv.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_drv.c) for Poulsbo. Platform MMIO, SGX-relative offsets and GPU virtual addresses must remain separate.

## USE code base fields

The upstream header declares:

| Quantity | Value |
| --- | --- |
| Register index | 0…15 |
| Register byte offset | 0x0a0c + 4 × index |
| Address-field mask | 0x01ffffff |
| Data-master mask | 0x06000000 |
| Data-master shift | 25 |
| Documented address alignment shift | 7 |
| Data master enumeration | vertex 0; pixel 1; reserved 2; EDM 3 |

The archived Vitrail public-field helper treats the raw field as a 25-bit value and checks the data master, not an unrestricted GPU VA. Its separate historical CPU address-packing helper uses `address >> 7` after a 128-byte alignment check. The [PDS reference](PDS.md) describes the software planning boundary. This is not proof of executable mapping, task entry or permission to program a bank.

For PDS_BASE, the Linux header declares address alignment shift 20 (1 MiB). Exact program DATA/CODE offsets and task layout still depend on qualified PDS behavior.

## MMU structure from public headers

The historical [sgxmmu.h](https://github.com/openpvrsgx-devgroup/linux_openpvrsgx/blob/32658967d560ab3f0fa99de9a3411906593cb639/drivers/gpu/drm/pvrsgx/1.7.862890/pvr/services4/srvkm/hwdefs/sgxmmu.h) describes 4 KiB pages (shift 12), 10-bit directory and page-table indices, directory mask 0xffc00000 and table mask 0x003ff000. For the ordinary nonextended address configuration its PDE/PTE address mask is 0xfffff000. The conditional wide-address forms differ and must not be mixed. PTE flags exposed by the header include valid, write-only, read-only, cache-consistent and EDM protection.

These are field facts, not a mapping algorithm for every device. See Linux [mmu.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/mmu.c) and [gtt.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/gtt.c) for historical platform implementation. The kernel remains responsible for using only mappings owned by the correct DRM context and for retaining them until all accesses stop.

## Unresolved register and packet groups

I have not established a complete register write allowlist, reset values, Ta/ISP/PBE control packet grammar, memory-side texture field layout for every mode, or all clock/IRQ combinations. PDS invalidation and BIF controls depend on the kernel's actual state. Keep those unresolved contracts off the production path until the appropriate source and hardware evidence are in the ledger.
