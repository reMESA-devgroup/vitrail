---
title: USSE ISA reference and bounded SGX535 profiles
tags: [usse, isa, shader, sgx535]
---
# USSE ISA Reference

**Target:** SGX535 revision 121. **Status:** partial; no claim of complete binary ISA coverage.

I represent each eight-byte instruction as two 32-bit little-endian words, named L (low, first in memory) and H (high, second). This representation is used in the historical Vitrail target profiles, and the separate public SGX545 reference describes the same word representation for that other core. Bit labels L[n] and H[n] here are numeric bit positions within each word. Do not use the SGX545 opcode map as a universal SGX535 specification.

```text
 byte offset:  0     1     2      3     4     5     6     7
              +----------------------+----------------------+
              |      L[31:0]         |      H[31:0]         |
              +----------------------+----------------------+
```

## Compiler representation versus hardware

The R110 internal host compiler `vitrail_usse_native.h` describes scalar operations and explicit semantic bindings. It is not an ISA definition. Its operation names include add/sub/mul/FMA, min/max, neg/abs, reciprocal/rsqrt, exponential/log/fraction, comparison/select, texture and uniform reads. That list describes the software IR, not a set of independently validated machine opcodes.

| Operand category | Host meaning | Hardware contract to establish |
| --- | --- | --- |
| PA | Inputs or fragment interpolants | Physical bank, scalar index, incoming PDS span |
| SA | Constants/secondary attributes and texture state | Prefix, load/transfer, sampler layout |
| TEMP | Allocated scalar temporary storage | Physical addressing and maximum live scalar footprint |
| O / output | Stage exports or pixel result | Linked output ordering, position, varying and final export |
| DRC | Sample/dependency channel | The actual wait and hazard rules, not a CPU fence |
| Immediate | Constant encoded directly in instruction | Width, representation, sign and modifiers |
| Predicate | Conditional execution | Selector mapping, side effects and validity by opcode |
| Repeat / mask | Vector or repeated component behavior | Repeat unit, per-op semantics and any pairing rules |

The compiler's storage budgets and enum values are not hardware limits. My historical host model separates NIR semantic location/component from the actual PA index and reports high-water TEMP usage in scalar dwords, not vec4 blocks. The physical subset changes with profile and resource linking.

## Bounded historical SGX535 sample encoding (R110-HOST)

The archived `vitrail_usse_sample.c/.h` record a historically decoder-informed ordinary 2D sample profile, using a scalar consecutive coordinate pair, state operand, a destination, and a matching WDF. The original historical source says this came from the rev121 decoder research; it is not evidence of an independently sourced complete instruction specification. I identify the source explicitly in [SOURCES.md](SOURCES.md), and do not distribute the decoder or its disassembly.

The implementation emits the following numeric field contributions for its restricted sample:

| Word | Field | Bits | Allowed in this implementation |
| --- | --- | --- | --- |
| L | state operand index | 13:7 | 0…127 as a numeric field |
| L | coordinate index | 20:14 | 0…127 as a numeric field |
| L | destination index | 27:21 | 0…127 as a numeric field |
| H | dependency channel | 0 | 0…1 |
| H | coordinate bank selector | 2 | TEMP=0, PA=1 |
| H | destination bank selector | 7 | TEMP=0, PA=1 |
| H | LOD mode field | 9:8 | The complete bounded body uses ordinary mode 0; helper exposes numeric 0…3 only |
| H | dimension field | 11:10 | ordinary 2D body uses 1; helper also accepts numeric 2 for 3D, not qualified 3D sampling |
| H | channel/repeat contribution | 15:12 | fixed 0xf for this specific body |
| H | high opcode contribution | 31:27 | 0x1c |

Fixed contributions in L include bits 31:30 = 3 for this selected profile; the bounded implementation accepts no arbitrary modifiers, predicates or additional flags. Matching dependency handling, program export and termination are separate. The profile's sample body occupies 16 bytes including its WDF; this is **not** a complete fragment shader, an independent binary encoding origin certificate, or a hardware execution admission path.

### Independent adjacent-core comparison

The MIT [SGX545 XML](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/mesa/src/sgx/isa/sgx.xml) identifies a sample-class opcode 0x1c and operand field windows corresponding to L[13:7], L[20:14], L[27:21], H[9:8] and H[11:10]. Some windows numerically agree with the historical target profile. The XML includes additional fields and conditions that are not established for SGX535. I keep the matching positions as hypotheses corroborated by another published specification, not proof that the complete encoding, footprint or semantics transfers.

### Scalar move carrier (R110-HOST)

The archived `vitrail_native_static_pds.c` recognizes a selected six-component vertex-copy carrier from its internal compiler. In its exact restricted checks:

- destination index is extracted from L[27:21], source index from L[13:7];
- the fixed L contribution is `0xa0000000` for the selected scalar copy form;
- the selected H word is fixed `0x28811001`;
- both source and destination are bounded to six canonical PA/output lanes in that specific carrier, with no repeated destination, and the tail is separately checked.

This is documentation of an existing tagged historical implementation, not a statement of where its encoding was first derived. An independent implementer must verify the target form; it is not a general-purpose MOV or arbitrary bank encoder. The adjacent-core XML declares those two number field positions for its own move class, but additional bank, format, mask, predicate and scheduling bits require separate target validation.

## Other-core instruction descriptions (SGX545 only)

I refer to the following fields for building comparative tools and tests, **not** for admitting SGX535 instructions:

| SGX545 reference family | Documented field examples |
| --- | --- |
| MOV | L[13:7] source number, L[27:21] destination number; H[1:0] destination bank, H[18] end, H[23] skip-invalid |
| SMP | L[13:7] state number, L[20:14] coordinate number, L[27:21] destination number; H[0] DRC, H[9:8] LOD, H[11:10] dimension |
| WDF | Other-instruction family, H[0] DRC; SGX545-specific fixed pattern in XML |
| LIMM | Immediate load, split immediate fields; use the published XML definition |
| FMAD / float ALU | Operand, format and repeat fields in the published XML; do not infer target support by mnemonic |

Source: [MIT SGX545 instruction XML](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/mesa/src/sgx/isa/sgx.xml), Copyright © 2026 Joseph Telaak, and its [ISA documentation](https://github.com/The1TrueJoe/powervr_sgx/blob/ec4f94e7770d099fea65b79c906449dc98f112b5/docs/ISA.md). The reference names and fields above are a small comparison, not a copied XML implementation or a complete field table for this target.

## Implementation checklist for a real ISA encoder

For each instruction form I require: exact core revision; public or approved independent fact source; opcode mask/pattern; complete operand and modifier fields; unused/reserved bit policy; allowable bank/index combinations; precision and dependency effects; exact independently generated golden byte vectors; negative cases; assembler ↔ decoder self-consistency; and physical execution comparison with independently selected input/output values.

> [!WARNING]
> An assembler/disassembler round trip proves internal consistency. A historical vendor decoder result identifies a hypothesis; it does not establish an independently sourced implementation or prove execution. A full program must also be valid as part of its PDS, register allocation, output and termination contract.

What remains unresolved for this target: full register bank and predicate map, all ALU opcode fields, instruction pairing/scheduling, repeat semantics across all forms, flow-control encodings, all precision/modifier behavior, all texture sample modes, full output/END rules, and actual resource limits. The available restricted profiles are not enough to claim a complete OpenGL 2.1 or GLES2 compiler.
