# 2D-02 — Public command field datasheet (Poulsbo)

Original reference for the bounded packer. Numerical facts are corroborated against the public Linux v5.10 [psb_reg.h](https://github.com/torvalds/linux/blob/2c85ebc57b3e1817b6ce1a6b703928e113a90442/drivers/gpu/drm/gma500/psb_reg.h), which preserves Intel/Imagination copyrights and GPL-2.0-only notice. No upstream implementation body is copied into this MIT packer.

| Field | Representation used |
| --- | --- |
| Header | High nibble; source/destination surface class 9/A |
| ARGB8888 | Format value 0x60000 |
| Pitch | Low 15 bits, byte stride |
| Address | 4-byte aligned offset in selected 256 MiB window |
| Source/destination origin | X bits 23:12; Y bits 11:0 |
| Extent | Width bits 23:12; height bits 11:0 |
| Copy order | Two bits at bit 23 of blit control |
| ROP pair | 0xCCCC source copy; 0xF0F0 constant-fill/pattern |
| Flush | Class F |
| Fence | Class 7; not a userspace receipt |

The four traversal modes are TL→BR (0), BR→TL (1), TR→BL (2), BL→TR (3). The C module serializes little-endian 32-bit words. The copy has ten words: fence, destination descriptor/offset, source descriptor/offset, source origin, blit, destination origin, extent, flush. Fill has seven words and no source surface. The planner checks dimensions <=4096, rectangle extents <=4095, pitch and byte spans. These are narrow software admission limits, not claims of exhaustive hardware capability.

Public status fields include busy and completion count, but a status flag alone cannot identify the correct retired allocation. The kernel must prove the corresponding completion. Do not program the FIFO from arbitrary user space.
