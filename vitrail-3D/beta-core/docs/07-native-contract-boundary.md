# 07 — Native submission contracts not covered by a public register map

CPU-accessible register fields are one piece of the backend, not a
description of GPU-native instruction encodings. The public [event
decoder](../regs/README.md) decodes selected known public fields from
obtained status snapshots; a backend still needs per-submission
ownership, event correlation, MMU visibility and retirement.

| Path in historical Vitrail work | Missing public implementation contract |
| --- | --- |
| vitrail_usse_native.c and linkage | Revision-specific instruction fields, termination, data banks and link dispatch |
| vitrail_pds_structure.c / vitrail_pds.c | Program data placement, input DMA, task control mode and instruction encoding |
| vitrail_ta_index.c / vitrail_ta_scene.c | Native dispatch and draw list grammar; tile/parameter initialization and retirement |
| vitrail_render_target.c / vitrail_depth_scene_image.c | Exact ISP depth/visibility state and PBE target emission |
| vitrail_persistent.c | Complete owned-resource native submission state and validators |
| vitrail_screen.c | Full integration with the preceding verified producers |

The names identify the local development structure, not published complete
programs. A dependency audit found interrelated files that cannot be
cleared by removing a comment or replacing an include. The corresponding
implementations are not distributed in this public selection.

The [TI AM335x SGX architecture description](https://www.ti.com/lit/ug/spruh73q/spruh73q.pdf)
(Chapter 5) is a public manufacturer description of SGX530, useful to
corroborate the conceptual roles of the data masters, scheduler, PDS and
shader engine. It does not specify the SGX535 revision 121 command/ISA
bits. Linux's documented GMA500 base/interrupt registers likewise do not
supply a native scene assembler. Do not import another core's instruction
stream on that basis.

When establishing an independent implementation, record the exact source,
license, revision and field-level proof. A valid host byte layout is only
an intermediate check. An executable native scene needs verified
ownership, stage linkage, actual hardware execution and pixel evidence.
