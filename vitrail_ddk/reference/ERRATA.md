---
title: SGX535 revision-specific errata
tags: [sgx535, errata, brn, revision]
---
# Hardware errata — SGX535

I keep revision-specific workarounds separate from platform-specific software behavior. The [historical GPL sgxerrata.h](https://github.com/openpvrsgx-devgroup/linux_openpvrsgx/blob/32658967d560ab3f0fa99de9a3411906593cb639/drivers/gpu/drm/pvrsgx/1.7.862890/pvr/services4/srvkm/hwdefs/sgxerrata.h) defines the following named flags for SGX535. See [the CSV](tables/sgx535-errata.csv) and [source manifest](SOURCES.md).

| Revision | Named workaround IDs selected by the inspected header |
| --- | --- |
| 112 | 23281, 23410, 22693, 22934, 22997, 23030 |
| 113 | 22934, 23281, 23944, 23410 |
| **121** | **22934, 23944, 23410** |
| 126 | 22934 |

The names identify compile-time workaround selections; a flag is not a full erratum description. The table applies to the inspected header, not every DDK release or board. Do not apply SGX540, 544 or 545 flags to SGX535.

## Revision 121: observed software uses

| ID | What the pinned GPL source actually does | What remains unresolved |
| --- | --- | --- |
| 22934 | [sgxfeaturedefs.h](https://github.com/openpvrsgx-devgroup/linux_openpvrsgx/blob/32658967d560ab3f0fa99de9a3411906593cb639/drivers/gpu/drm/pvrsgx/1.7.862890/pvr/services4/srvkm/hwdefs/sgxfeaturedefs.h#L198) disables the multi-event-kick feature when this flag is defined. | Full hardware failure condition and an independently validated alternative. |
| 23944 | [sgxreset.c](https://github.com/openpvrsgx-devgroup/linux_openpvrsgx/blob/3f8cb21348dce9dea787e3cde787f35840171a15/drivers/gpu/drm/pvrsgx/1.7.862890/pvr/services4/srvkm/devices/sgx/sgxreset.c#L347) gates a BIF pause/fault-clearing path during reset on this flag. | Physical failure mode, target-specific timing, safe reset/coexistence proof. |
| 23410 | [sgxreset.c](https://github.com/openpvrsgx-devgroup/linux_openpvrsgx/blob/3f8cb21348dce9dea787e3cde787f35840171a15/drivers/gpu/drm/pvrsgx/1.7.862890/pvr/services4/srvkm/devices/sgx/sgxreset.c#L118) conditionally adjusts TA requester directory selection; [sgxinit.c](https://github.com/openpvrsgx-devgroup/linux_openpvrsgx/blob/3f8cb21348dce9dea787e3cde787f35840171a15/drivers/gpu/drm/pvrsgx/1.7.862890/pvr/services4/srvkm/devices/sgx/sgxinit.c#L1909) also selects a different general mapping heap sharing type when multiple contexts are enabled. | Exact silicon cause, correct independent isolation semantics and qualified recovery. |

Do not infer an erratum's complete remedy by copying its name. The historical source and specific DDK's conditional branches can guide review; the independent driver has to establish its own safe initialization order, isolation, and stop/recovery guarantees. In particular, a shared heap policy cannot be adopted blindly if it violates client isolation.

For each new erratum experiment I record the target revision, triggering conditions, existing device state and reference outcome, a safe bounded test, relevant trace, whether any operation was actually issued, and the exact change. A refused command is not evidence of a silicon erratum. No claim in this file adds a newly verified runtime workaround.
