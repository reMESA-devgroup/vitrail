# Source manifest and evidence policy

I record this reference independently of Vitrail's historical general provenance, which is preserved at [PROVENANCE.md](../../PROVENANCE.md). The hardware target is SGX535 rev121. The fact database is incremental: no unknown field is silently promoted.

## Evidence labels

| Label | Interpretation |
| --- | --- |
| PUB-535 | A numeric definition explicitly present in a GPL-licensed historical SGX535 header. Not automatically a physically qualified value. |
| PUB-LINUX | Numeric field or software behavior in upstream Linux gma500 v5.10. |
| CROSS | Identical same-name numerical definition in both of the above sources. Not proof of a legal write sequence. |
| R110-HOST | Archived Vitrail R110 implementation or its documented host-side contract, not a public ISA specification or new physical validation. |
| HISTORICAL | Earlier reported target evidence; includes author recollection or retained test notes; cite exact scope, not a new test. |
| OTHER-CORE | A published reference for another SGX5xx core. Do not treat it as an SGX535 encoding. |
| UNKNOWN | Not established by the reviewed material. No raw encoding or runtime admission. |

## Primary reviewed source files

### Linux v5.10

Repository: [Linux v5.10 GMA500](https://github.com/torvalds/linux/tree/v5.10/drivers/gpu/drm/gma500). The files below carry GPL-2.0-only notices. Original Intel, Imagination Technologies and related notices remain applicable; I am documenting numeric facts and interface behavior rather than relicensing the files.

| Source | Git blob SHA | Role |
| --- | --- | --- |
| [psb_reg.h](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_reg.h) | `fb22bac5bb748763684e8d1bebd5427c82c2cd5c` | Core register fields |
| [psb_drv.h](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_drv.h) | `9569263413164f861724bc378eb6b728a294baec` | PCI/BAR/SGX aperture and MMU definitions |
| [psb_drv.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_drv.c) | `34b4aae9a15e3ee94de91020a67f43fe91b195f3` | Device admission and initialization |
| [accel_2d.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/accel_2d.c) | `adc0507545bf7e3596c8519125c3b7be6798e058` | 2D software usage |
| [psb_device.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_device.c) | `ece994c4c21ac0c4b1b7813143910981bcdb6c1c` | Poulsbo power/display |
| [psb_irq.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_irq.c) | `361e3a0c5ab6b56b5405566d39fcefa338b3c8f0` | Interrupt handling |
| [mmu.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/mmu.c) | `505044c9a6732483411d4d03a8afe9fab7cb7db4` | MMU integration |
| [gtt.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/gtt.c) | `9278bcfad1bf4423cc44de353e60d0c7981256a1` | GTT integration |

### Historical SGX kernel headers (GPL version 2)

Original copyright: **Imagination Technologies Ltd.** The inspected files explicitly state GNU GPL version 2. They were obtained from the pinned public source mirror below because the recorded TI cgit endpoints could not be re-opened in this review. The mirror is not evidence of the exact historic TI revision used for any older Vitrail work. I retain the source copyright and GPL designation for extracted register tables.

| File | Git blob SHA |
| --- | --- |
| [sgx535defs.h](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/kernel/src/services4/srvkm/hwdefs/sgx535defs.h) | `66f216668a0b2f6c80e604d53b5683b821b3a1a0` |
| [sgxerrata.h](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/kernel/src/services4/srvkm/hwdefs/sgxerrata.h) | `b698acc67dbead68347a09b235ddc01d3636352b` |
| [sgxfeaturedefs.h](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/kernel/src/services4/srvkm/hwdefs/sgxfeaturedefs.h) | `6427e7e652387a99a53bf03040d60d1a9df67f52` |
| [sgxmmu.h](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/kernel/src/services4/srvkm/hwdefs/sgxmmu.h) | `1b265f1d40134cebd2f614f589077ce175173e86` |
| [sgxreset.c](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/kernel/src/services4/srvkm/devices/sgx/sgxreset.c) | `519783f9fac050c643867a451c8fe1d1bc924e9a` |
| [sgxinit.c](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/kernel/src/services4/srvkm/devices/sgx/sgxinit.c) | `d75fcaba6bdb4ee1e1855a5c4585465444536cf0` |

[GPL-2.0-only license text](../../LICENSES/GPL-2.0-only.txt). I do not relicense the extracted tables under the project's default MIT license.

### Public adjacent-core instruction reference

The following publicly published MIT-licensed XML instruction descriptions identify themselves as **SGX545**, not SGX535. They provide a comparison reference and specific field hypotheses to test separately. Original copyright © 2026 Joseph Telaak, retained as the source attribution; no XML implementation is copied into Vitrail by this documentation.

| File | Blob SHA |
| --- | --- |
| [USSE XML](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/mesa/src/sgx/isa/sgx.xml) | `57e82c5a48b01d694ca3353b05b5c93bc857e95b` |
| [PDS XML](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/mesa/src/sgx/pds/sgx_pds.xml) | `d8f94a36eb61621d0c1540c81865523712020e62` |

The accompanying [ISA description](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/docs/ISA.md), [PDS description](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/docs/PDS.md) and [porting notes](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/docs/porting/isa.md) explain the comparator's methodology and target. Do not substitute nonmatching core data in a SGX535 driver.

### Vitrail historical R110 implementation

I inspected the exact preserved R110 archive, identified by SHA-256 `d91336de4a6c46587765ed1f817779b1da8047d65b4e8c96d2540ef773fe6534`, and kept its original sources unmodified. It is a retained local work tree, not an upstream-approved implementation or independently cleared instruction corpus.

| Original file below `r105-full/tree/src/gallium/drivers/vitrail/` | SHA-256 | Use |
| --- | --- | --- |
| `vitrail_program_registers.c` | `a7db5ee8a93049627d831c335d47451ad59eeec2825e5367120846844b8d8b40` | Arithmetic over precisely cited public register fields |
| `vitrail_program_registers.h` | `9af71063094fc34c1183d3f96fc0cab252439ed116ea03a9d966788f3d80f214` | Planning and bounds contract |
| `vitrail_native_static_pds.c` | `bf667715c318d3ae2032fdf31f44079262e869462f0b2221278f9993df176a61` | Historical selected shader/task carrier contract |
| `vitrail_native_static_pds.h` | `2b595a7ebdf9a7a001ad71a1a4db905ce7e4246f42bdd90a840565dcb51c34cb` | Historical sizes and linked interface |
| `vitrail_usse_sample.c` | `09e5d3ac6cc9dd0c4650ef8adac0c5e799a0dbac1a41b20f42364c82dfea489a` | Narrow, historically decoder-informed sample encoding |
| `vitrail_usse_sample.h` | `aeff243948230245cd5500686c6bae4d5faaf2e2a68be6ef5360fb966bed69ef` | Explicit restrictions and uncertainty for that sample body |
| `vitrail_usse_arithmetic.h` | `77512e049da243fe57212b0379ead0d2ac8e4f5193ce63d94134555534ab28bf` | Historical CPU arithmetic profile claims with scope limits |
| `vitrail_usse_native.h` | `611c24fa8c7c365e12d1c6e33d76ce42a96f148d4450a14a1896caad28a67701` | Internal host IR and metadata, not opcode values |

The kernel file `kernel/include/remesa/scene_packet.h` has original SHA-256 `93d5d8bf8831325faa55c754d20fe3ce69e442eb309cf41c59ef094cc50965f5`. It defines software metadata, explicitly not an ioctl ABI or raw SGX stream.

Historical decoder-assisted records are identified as such; I do not represent them as independently sourced clean-room encodings. I am not publishing proprietary binaries or decompiler output, and I do not reproduce unresolved vendor-derived program templates. A developer seeking independent implementation must validate an acceptable reference corpus first.

## Licensing of the DDK reference

The register and errata tables are attributed to the public GPL source headers above, and retain that license designation. Adjacent-core descriptions are linked to their named MIT-licensed XML source. The project's own commentary is under the repository's default license where applicable. No claim of legal clearance, complete ISA equivalence, or complete command provenance follows from a table entry.
