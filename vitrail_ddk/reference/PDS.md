---
title: SGX535 PDS reference
tags: [pds, dispatch, data-sequencer, shader-link]
---
# PDS Reference

I treat PDS (programmable data sequencer) as the mechanism connecting owned program/data storage and GPU tasks. It is not a replacement for USSE arithmetic, and a host metadata plan is not machine code.

```mermaid
flowchart LR
 B["Vertex / constant / texture state"] --> D[("DATA segment")]
 C[("CODE segment")] --> P(("PDS task processor"))
 D --> P
 P -->|fetch / state / launch| U(("USSE shader task"))
 U --> O[("Stage results")]
```

## Public launch registers (SGX535 platform)

The [Linux gma500 v5.10 header](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_reg.h) specifies USE_CODE_BASE0…15, 0x0a0c + 4 × bank, 25-bit address field and two-bit data master at shift 25. The PDS_EXEC_BASE offset is 0x0ab8 with address alignment shift 20. The PDS_INV and PDS_PC_BASE field families are in the [public SGX535 register CSV](tables/sgx535-registers.csv).

The historical Vitrail `vitrail_program_registers.c` host helper, sourced explicitly from public gma500 register definitions and a historical public CPU call site, implements these planning rules: 128-byte aligned USE base, raw address field = base >> 7, 16 code banks, a historical software entry window of 0x80000 bytes, and PDS base alignment of 1 MiB. The software helpers do not certify fetch, dispatch, pinning or bank ownership. See the [register reference](REGISTERS.md).

### Historical host relocation projection

The archived helper's bounded lower-19-bit CPU fixup places bank at bits 3:0, entry offset bits 18:15 into bits 7:4, and entry offset bits 14:4 into bits 18:8. This is a numerical host relocation projection for a retained allocation and aligned entry, **not** the complete PDS DOUTU task-control word. Upper control bits are intentionally unresolved in this helper. The precise historical source claim is recorded in the source's original comments; the physical dispatch interpretation requires independent corroboration. An implementation must not take a successful fixup as permission to execute.

## Descriptors and ordered transfer

| Program family | Expected input/output contract to prove |
| --- | --- |
| Vertex fetch | Index, stride, source BO/span, target PA allocation and linked vertex task |
| Secondary attributes | Initialized constant words, prefix policy, extent, destination SA and task dependencies |
| Fragment primary | Linked VS exports, interpolation selectors, texture-state delivery and fragment task |
| Sampler prefetch | Exact descriptor count/format, resource lifetime, PA/SA result slots and fragment consumer |
| Event / auxiliary | Verified task class, output target, ownership and bounded terminal behavior |

I separately track DATA and CODE lengths, relocation sites, initialized words, alignment, program variant, expected destination spans, and the entire retained buffer set. The DATA store is not a generic region into which software can write arbitrary GPU addresses.

## Historical target carrier dimensions (R110-HOST)

The retained `vitrail_native_static_pds.h/.c` profile documents canonical POSITION.xyzw + TEX0.xy: six float32 PA values in the fetch order, no secondary transfer, a prefetched sampler0 result in packed PA0, and an eight-byte pixel export. The host template declares:

| Field | Historical value |
| --- | ---: |
| PDS template bytes | 260 |
| Reserved VS code region | 96 bytes |
| Reserved FS code region | 16 bytes |
| Combined reserved code image | 112 bytes |
| Exact reference VS | 16 bytes |
| Alternate separately gated VS | 56 bytes |
| Prefetched fragment export | 8 bytes |

These describe **one historical carrier ABI** only. The alternate route is separately gated and is not proof of general execution. It does not imply that the exact template works for arbitrary attributes, interpolation, sampler counts or normal vertex transformations. A historical fixed prefetch program and dynamic PDS generation are distinct capabilities.

The earlier archived `vitrail_pds_structure.h` distinguishes CPU-side descriptor construction and numerical word classes from verified GPU instructions; it explicitly retains unknown/masked fields and symbolic relocations. I do not publish its binary-informed template as an independent PDS ISA reference.

## Public comparative PDS instruction fields (SGX545, not SGX535)

The [public MIT SGX545 PDS XML](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/mesa/src/sgx/pds/sgx_pds.xml), Copyright © 2026 Joseph Telaak, describes 32-bit instruction words and separate DATA records. It identifies the following move/dispatch field windows for that core:

| Family | SGX545 field |
| --- | --- |
| MOVS | destination bits 4:0 |
| MOVS | four two-bit selectors at bits 6:5, 8:7, 10:9 and 12:11 |
| MOVS | pair index fields at bits 17:13 and 23:18 |
| MOVS | class bits 31:30 = 0 |
| HALT | low 24 bits zero, bit 27 set, high nibble 0xa |

The same XML also specifies DOUTU, DOUTD, DOUTI and DOUTA data records in separate encode-only roots. The [PDS documentation](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/docs/PDS.md) is specific to SGX545. None of the above is a production SGX535 opcode table. Use it to formulate differences to verify, not to issue arbitrary words.

## Missing target-specific contracts

- Confirm target instruction width and all opcode/predicate/condition bit meanings by independent qualified evidence.
- Establish target DS0/DS1 bank placement and true destination/selector behavior.
- Verify operand register limits, interleaving, DATA alignment, exact task words, secondary DMA descriptors, and task resource fields.
- Verify fragment interpolation, DOUTI/DOUTU/DOUTD routing, sampler state and all linked vertex/fragment variants.
- Establish precise terminal instructions, synchronization and error handling across repeated jobs.

For implementation, require golden command bytes, complete initialized resource descriptions, negative cases, and distinct physical A/B tests. A PDS descriptor count passing in a software fixture is not proof of correct fetch or task launch.
