# Vitrail binary command reference — part 1

<figure class="ddk-embed">
<iframe loading="lazy" title="Interactive binary inspector" src="assets/hardware/index.html#binary"></iframe>
<figcaption>Interactive binary inspector · <a href="assets/hardware/index.html#binary">Open standalone view</a></figcaption>
</figure>

**Status:** R140 software metadata grammar, not a complete SGX535 hardware instruction specification. Target evidence: Poulsbo SGX535 revision 121. The hardware VDM/TA/ISP/PBE stream is a separate binary format. This page does not authorize arbitrary register writes or a direct submit.

## 1. Reference identity

The following R140 source files are MIT-identified project interfaces. The hashes identify the exact reviewed source snapshot; they are not a declaration of the provenance of every hardware constant.

| Source under `tree/src/gallium/drivers/vitrail/` | SHA-256 |
|---|---|
| `include/remesa/scene_packet.h` | `f93edf3088288440f7d1ee799db4e40852e9ff64adfa79aa7d54f40193fbaf22` |
| `include/remesa/render_scene_uapi.h` | `74df2ae5d283e06ff2094fdd05037514f4097e6ec9e0f0fbc8f7e4447b3b1cc8` |

The compact section serializer is `remesa_scene_packet_commands_profile`. It serializes already validated project metadata, not GPU code, pointers, physical addresses or MMIO instructions. This is an implementation-specific little-endian representation on the i386 target; the C serializer uses native 32-bit words and memcpy. It is not an endian-neutral interchange specification.

## 2. Compact metadata record grammar

Every field below is one unsigned 32-bit word in the reference serializer. Owner, serial, version, binding registry and counts live in the enclosing packet; ownership is not inferred from the compact section bytes on their own.

Let U be the USE record count (1–55) and W the vertex/index window count (1–17).

| Offset (bytes) | Size (bytes) | Record |
|---:|---:|---|
| 0 | 32 | actions, 8 words |
| 32 | 80 | controls, 20 words |
| 112 | 16 | USE section header: version, length, U, zero |
| 128 | 24 × U | USE records, 6 words each |
| 128 + 24 × U | 16 | window section header: schema 1, length, W, zero |
| 144 + 24 × U | 32 × W | windows, 8 words each |

USE length = 16 + 24 × U. Window length = 16 + 32 × W. Total = **144 + 24 × U + 32 × W**, at most 2,008 bytes. Capacity is checked before writing. Failure leaves the output, written count and section offsets unchanged. The caller must supply disjoint storage.

### Actions (base offset 0)

| Relative offset | Field |
|---:|---|
| 0 | schema (1) |
| 4 | bytes (32) |
| 8 | width |
| 12 | height |
| 16 | region_id |
| 20 | table_id |
| 24 | parameter_id |
| 28 | reserved (0) |

### Controls (base offset 32)

| Relative offset | Field |
|---:|---|
| 0 | schema |
| 4 | bytes (80) |
| 8 | width |
| 12 | height |
| 16 | color_pitch |
| 20 | depth_pitch |
| 24 | depth_cpp |
| 28 | clear_depth_bits |
| 32 | color_id |
| 36 | depth_id |
| 40 | ta_id |
| 44 | ta_offset |
| 48 | ta_bytes |
| 52 | background_id |
| 56 | background_offset |
| 60 | background_bytes |
| 64 | event_id |
| 68 | event_offset |
| 72 | event_bytes |
| 76 | depth_finalize |

These are software fields; the IDs must be held bindings. Pitch units are route-specific; do not reinterpret them as arbitrary byte strides without the paired validator contract.

### USE record (24 bytes)

`id, byte_offset, program_bytes, bank, data_master, reserved`.

The tagged field named reserved is historically overloaded by the typed shader-resource records; a nonzero value requires the validated version and exact permitted tag rather than being an arbitrary modifier. Do not interpret these bank/data_master values as the full USSE ISA operand layouts.

### Window record (32 bytes)

`index_id, index_offset, index_bytes, vertex_id, vertex_offset, vertex_bytes, vertex_count, reserved`.

The reserved word must be zero. Each index and vertex ID must be in the enclosing binding registry.

## 3. Admission and bounds

The common metadata checks nonzero owner and serial; 1–32 distinct nonzero binding IDs, access values 1 or 3; 1–55 USE and 1–17 windows; zero unused array slots; equal action/control dimensions; exact action/control lengths. Common controls schema 1 requires depth_finalize=0; schemas 2–4 require depth_finalize=1. Ordinary versions 1/2 are distinct from the explicitly diagnostic v3 envelope.

The generic scene request uses DRM command **offset 26**, not a register address. It carries the exact texture-session request structure plus context identity. Ordinary submissions require a bounded nonzero budget (≤10000 ms), zero response/reserved fields at entry and the correct route flags. Prepare-only/deep-only profiles are diagnostics, not hardware submit. The generic route requires at least 8 bindings, 2 USE records and 2 windows, controls schema 2 or 4, 16 ≤ width,height < 2048, equal color/depth pitch (width through 2048, multiple of 32), 4-byte depth and the tested 1.0 clear encoding. These are **software admission limits**, not silicon limits.

For schema 2, the generic validator requires TA length 96–4096 bytes, multiple of four. For schema 4 it requires 40 + 28 × (W−1) bytes, with a separate 76-byte case when W=2. These are admitted *lengths*, not a VDM opcode grammar. The first window must have three vertices, 48 vertex bytes and six index bytes; subsequent windows have additional stride/count/range restrictions. Each USE record must have exactly one read binding, valid typed shader metadata where applicable, and an admitted aligned program length. The backend must still resolve ownership, ranges and actual program/state images.

## 4. From metadata to hardware

| Layer | Current source starting point | Reference status |
|---|---|---|
| VDM / index and vertex setup | `vitrail_ta_index.c`, `vitrail_ta_scalar.c` | emitted stream paths exist; individual opcode and bitfield provenance audit remains |
| TA scene construction | `vitrail_ta_scene.c`, `vitrail_ta_zclear.c` | bounded known scene profiles; universal binary grammar not established |
| ISP / raster, depth and stencil | `scene_control_words.h`, `vitrail_depth_scene_image.c` | source-specific state serialization; independent field origin and semantic audit pending |
| PBE / render output | `vitrail_render_target.c`, `vitrail_render_pass.c` | tested color/depth output paths; complete PBE descriptor grammar unavailable |
| DPM / MMU and sequencing | `scene_dpm.h`, paired kernel | bounded experimental plans, not a universal initialization recipe |

Do not copy a raw register/value sequence or a stream merely because it produces a picture on one boot. Each hardware-format entry needs address unit, revision, word index, bit range, mask, value restrictions, relocation/ownership, permitted source with revision/license, negative tests and measured physical evidence. Entries without that proof remain unpublished as hardware definitions.

## 5. Reproducible fixture contract

A future hardware binary fixture must carry its exact source and license, inputs, command bytes **and relocation manifest** (not hard-coded physical addresses), resource sizes and ownership, state and expected entire target bytes, native receipt/retirement, error behavior and recovery. No proprietary firmware or other restricted artifacts should be bundled. Host encoding success is not evidence of physical execution.

Existing R140 fixture: two 1024×256 target comparisons and one 64×64 sampling comparison, 528,384 pixels exact, three retired native scenes, four native 2D copies, zero CPU copies on the Mini 12. This proves the bounded render/sample/reuse path with the R140 cached-vmap correction; it does not publish or independently establish all VDM/TA/ISP/PBE bitfields. The corresponding correction and fixture are in [the R140 kernel review](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-krn/review/r140/README.md).

## Next priorities

1. Provenance-verified VDM/TA/ISP/PBE opcode and field grammar.
2. USSE ISA: register banks, operand encodings, predicates and modifiers, exact semantic coverage.
3. PDS ISA and task descriptors, data-store/dispatch contracts.
4. Initialization, MMU, DPM and GPU sequencing.
5. Complete synchronization, error and recovery contracts.
6. Portable binary fixtures with actual physical oracles.

See [the DDK roadmap](ddk.md), [pipeline](pipeline.md), [registers](registers.md), [USSE](usse.md), [PDS](pds.md), [UAPI](uapi.md) and [validation](testing.md).
