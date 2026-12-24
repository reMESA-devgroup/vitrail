---
title: Command stream reference
tags: [sgx535, vdm, ta, isp, pbe, drm, 2d]
---
# Command Stream Reference

I separate three layers:

1. **Userspace/kernel UAPI:** versioned request, handles, counts, ownership and operation receipt.
2. **Internal scene metadata:** software-only typed description that binds retained objects and section metadata.
3. **Actual SGX command/data streams:** executable GPU-facing VDM/PDS/USE/TA/ISP/PBE state and command records.

A byte count in layer 2 is not a hardware packet encoding in layer 3. Do not serialize a userspace pointer, unchecked physical address, unknown opcode or opaque command into a production submission.

The newer [R140 binary metadata reference](../docs/binary-reference.md) gives exact field offsets, versioned admission rules and source hashes. This historical R110 material remains useful for comparison.

## R110 internal scene metadata — exact software format

In the preserved R110 source, `kernel/include/remesa/scene_packet.h` (SHA-256 `93d5d8bf8831325faa55c754d20fe3ce69e442eb309cf41c59ef094cc50965f5`) is explicitly a capture-to-native metadata contract. It is not the actual kernel ioctl layout and is not a GPU command list.

All listed record words are 32-bit software values. The owner and serial are separate 64-bit metadata fields. The compact internal section writer uses native-word serialization; the tested target is little-endian i386. This is not an independently established portable wire ABI.

| Record | Software extent | Fields in order |
| --- | ---: | --- |
| Actions | 32 bytes | schema, byte count, width, height, region ID, table ID, parameter ID, reserved |
| Controls | 80 bytes | schema, byte count, width, height, color pitch, depth pitch, depth cpp, clear-depth bits, color ID, depth ID, TA ID, TA offset, TA bytes, background ID/offset/bytes, event ID/offset/bytes, depth-finalization |
| USE record | 24 bytes | resource ID, byte offset, program bytes, bank, data master, profile/reserved word |
| Vertex window | 32 bytes | index ID/offset/bytes, vertex ID/offset/bytes, vertex count, reserved |
| Binding | 8 bytes | retained resource ID and access role; stored separately from compact command sections |

The compact software sections begin as follows:

| Offset | Section |
| ---: | --- |
| 0 | Actions (32 bytes) |
| 32 | Controls (80 bytes) |
| 112 | USE metadata list header (16 bytes) |
| 128 | USE records, 24 bytes each |
| 128 + 24 × use_count | Vertex metadata list header (16 bytes) |
| 144 + 24 × use_count | Vertex window records, 32 bytes each |

The source limits this historical representation to 32 bindings, 55 USE records and 17 vertex windows; the compact section maximum is 2,008 bytes. These values are host metadata limits, not the number of SGX hardware resources or an application-visible capability.

The [published kernel integration fragment](../../vitrail-krn/review/remesa_gem_scene_packet.inc) resolves owned backing IDs for the existing retained scene preparation path. It still depends on separate actual command validators and the matched kernel source. It supplies no unrestricted MMIO access or GPU command authority.

### Constraint examples in the metadata validator

- Owner and serial are required. Each binding ID is nonzero and unique.
- Unused entries and reserved fields must remain zero except documented versioned profile fields.
- Actions and controls dimensions must agree. Every referenced resource ID must be in the binding table.
- USE and vertex entries must be nonempty and have valid owned spans under the eventual kernel mapping; profile-specific gates do not follow merely from valid metadata.
- Capacity is checked before compact output changes. The kernel must authenticate the actual GPU images and job ownership independently.

The versioned metadata records are a historical implementation, not a proposed general stable UAPI. They help explain how to architect the interface; do not confuse their schema fields with hardware opcodes.

## SGX 3D hardware command groups

| Group | Contract an independent implementation must establish | Status in this public reference |
| --- | --- | --- |
| VDM | Exact primitive/index descriptor grammar, list termination, vertex task references | Partial architecture; complete target binary encoding unresolved |
| Vertex PDS and USE task | DATA/CODE placement, original context and resource spans, entry/task fields | Narrow software profiles and launch register facts in [PDS.md](PDS.md) |
| TA / parameter memory | Dataset/regions, list layout, bounds, tile state and correct lifetime | Host metadata identifies resources; raw grammar not established here |
| ISP | Visibility, depth/stencil, per-pass state, clipping and culling | Functional historical scopes; complete command field map unresolved |
| PBE | Render target packing, format/pitch, store direction and completion | Historical target behavior must be qualified per format; complete words unresolved |
| Fragment | Iterators, PDS input selection, USSE, sampler storage and export | Restricted historical instruction profiles in [USSE-ISA.md](USSE-ISA.md) |
| Completion | Issued job identity, event/IRQ correlation, fence and safe retirement | Linux register and software interface references; physical guarantees require proof |

For each hardware packet I would require the origin and per-field qualification, exact re-encoding, relocation slots, trusted object ranges, termination and negative tests, plus independent physical output. Unknown opcode values must remain unaccepted.

## A genuinely public command grammar example: Poulsbo 2D

The upstream GPL gma500 source provides a separate, concrete 2D grammar. It does not describe SGX 3D. The numeric block headers below are from [psb_reg.h](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_reg.h) and usage from [accel_2d.c](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/accel_2d.c), both GPL-2.0-only with original notices.

| Block header | Published value |
| --- | ---: |
| CLIP | 0x00000000 |
| PAT | 0x10000000 |
| CTRL | 0x20000000 |
| SRC_OFF | 0x30000000 |
| MASK_OFF | 0x40000000 |
| reserved 1/2 | 0x50000000 / 0x60000000 |
| FENCE | 0x70000000 |
| BLIT | 0x80000000 |
| SRC_SURF | 0x90000000 |
| DST_SURF | 0xa0000000 |
| PAT_SURF | 0xb0000000 |
| SRC_PAL | 0xc0000000 |
| PAT_PAL | 0xd0000000 |
| MASK_SURF | 0xe0000000 |
| FLUSH | 0xf0000000 |

The source and destination stride masks are `0x7fff` at shift 0. The documented rectangle destination x/y fields are each 12 bits: x at shift 12 and y at shift 0; size fields use the same positions. The source offset has corresponding x/y fields. The copy-order field mask is `3 << 23` with four traversal codes; source-copy ROP is `0xcccc`.

The upstream framebuffer-copy path constructs a bounded sequence comprising a fence block, destination surface information, source surface information, source coordinates, blit operation, destination coordinates, extent and a flush. It uses the correct overlap traversal direction and platform format/pitch definitions for its supported path. It is not a raw user-mode submit API: a modern independent kernel must resolve owned resources, verify format and spans, synchronize and handle errors safely. Never interpret a reserved block as a normal command.

I include this contrast because a complete public command reference is useful: values **and** field meaning **and** a real public call-site example. The separate 3D command table is not yet at this standard.

## MSVDX is separate

The H.264 controller has its own firmware transport and command families. Use [MSVDX command provenance](../../vitrail_vc/COMMAND-PROVENANCE.md) and [MSVDX handbook](../../vitrail_vc/BUILDING-AN-MSVDX-DRIVER.md) rather than applying SGX register definitions to decoder commands.
