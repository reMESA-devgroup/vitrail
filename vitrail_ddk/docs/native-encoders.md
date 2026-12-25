# Native encoder engineering: USSE, PDS, VDM and TA

Target: Intel Poulsbo / SGX535 rev121. This chapter is an implementation sequence and a boundary specification. It supplies the public portions of the address codec, not invented binary instructions.

A complete independent driver needs a compiler, **independently validated native encoders**, a kernel that owns device execution, and a consumer that sees the right pixels. These are independent gates; a successful serializer must not remove an execution gate.

## 1. USSE compiler and stage linker

A shader starts with a validated NIR program, lowered to scalar operations and explicit input/output semantics. Build one liveness interval per scalar value, allocate physical registers only against confirmed bank constraints, and retain uniform and sampler bindings as relocations.

| Step | Input | Output | Verification |
|---|---|---|---|
| Normalize | shader IR, stage | typed scalar operations | compare exact semantic results for selected input vectors |
| Schedule | instructions and dependencies | scheduled instructions | no read-before-write; loads wait on correct dependency |
| Allocate | liveness, stage interface | bank/index assignments | no live overlap; reject unsupported high-water marks |
| Encode | checked typed operands | verified instruction words | legal opcode/mask, bank, modifier, reserved bits, endian behavior |
| Link | VS outputs, fragment inputs, constants | immutable linked stage objects | matching component/precision/role and retained byte ranges |
| Complete | program and export contract | executable stage candidate | actual revision-specific termination and target comparison |

A shader IR enum is **never** an opcode. A numeric register field is not necessarily a byte-address. A register bank index used to choose a USE code base is different from a shader operand bank. The full binary instruction encoding, per-opcode modifiers, exported results, control flow, and task end semantics are not independently qualified in this public selection.

Published starting points:
- [Shader storage, semantic draw and texture contracts](https://github.com/reMESA-devgroup/vitrail/tree/vitrail-ng/vitrail-3D/beta-core).
- [Public register helper](https://github.com/reMESA-devgroup/vitrail/tree/vitrail-ng/vitrail_ddk/reference/helpers) for numeric launch addressing.
- [USSE overview](usse.md) and [shader operations](ops-shader.md).

## 2. PDS: DATA, CODE and the task interface

A data sequencer program is responsible for moving validated data and launching work. Treat its DATA and CODE as separate immutable byte ranges. Describe each input by source object, byte offset, length, stride, destination semantic and consumer stage; the link step checks the complete extent before any native words can be considered.

~~~mermaid
flowchart LR
 V["Vertex or constant bindings"] --> D["Owned DATA records"]
 C["Verified PDS instruction body"] --> L["Link and resolve relocations"]
 D --> L
 U["Owned USSE entry plan"] --> L
 L --> T["Task launch encoding (target grammar needed)"]
 T --> X["Independent kernel command validator"]
~~~

Do not derive a PDS action opcode from the fact that Linux exposes an execution-base register. Nor does a register codec determine instruction width, DATA store placement, DMA routing, task words, hardware alignment of the program, or termination. These are separate target-native contracts.

### Public USE and PDS addressing slice

[Linux v5.10 psb_reg.h](https://github.com/torvalds/linux/blob/v5.10/drivers/gpu/drm/gma500/psb_reg.h) exposes USE code base registers and PDS_EXEC_BASE. The already-published helpers enforce a 25-bit USE address-field representation, two-bit data-master field, 16 bank indices, and 1 MiB aligned PDS execution-base address. A field representation is not evidence of a validated launch.

The host lab prints a USE base-register word for a **synthetic** address and a PDS base value. No task-control or ISA word is generated. The entry helper and fixup decoder are also available separately. They are arithmetic over the documented historical software packing, never a live write recipe.

## 3. VDM: producing an immutable draw description

Vertex data master dispatch depends on primitive topology, index and vertex window, vertex-fetch layout, task linkage and end-of-list rules. Validate topology before deriving index counts. For an indexed triangle list, each index must identify an initialized vertex; memory validation alone cannot determine whether the index selection is correct.

An implementation must derive each referenced span using checked arithmetic:

- Index bytes: count × input index type width; account for starting index offset.
- Attribute bytes: starting offset + maximum referenced vertex × stride + attribute width; validate against the retained object.
- Each enabled attribute belongs to a declared slot; disabled slots use explicit constant semantics.
- Primitive restart, base vertex, instancing and clipping must be defined separately from a plain triangle.

The existing [semantic draw packet](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/include/remesa/draw_packet.h) is an executable host reference for a bounded projected flat triangle only. It is not a native VDM packet. Use a typed renderer state representation until the complete native grammar can be sourced and qualified.

## 4. TA, ISP, PBE: from transformed geometry to attachment stores

The TA splits screen geometry into tiles and tracks parameter-memory lifetime. ISP coverage and visibility/depth/stencil operate with linked interpolation and fragment tasks. PBE writes the target according to format, addressing and store policy. A scene can expose many different opportunities for execution overlap; the architectural sequence here does not prescribe register write order.

| Producer | Needs | Contract to qualify |
|---|---|---|
| VDM | vertex/index windows, topology, VS task | opcode and complete record grammar; bounded termination |
| TA | extent, region mapping, primitive and state data | exact allocation bounds, list layout, tile iteration and ownership |
| ISP | target geometry, visibility, raster rules | coverage and interpolation, culling, depth/stencil and clip state encodings |
| Fragment dispatch | linked varyings/constants and textures | PDS and USSE task contract |
| PBE | target format, dimensions, pitch and mode | packing, destination footprint, attachment write completeness |

Separate memory used for commands, parameters, source data, shader code and output attachments. No entry should overlap a writable region while treated as immutable program data. A valid target pitch must be paired with its actual format and modifier. Reset or cleanup must preserve unretired resources until independently qualified hardware quiescence; an elapsed timeout is not proof of DMA inactivity.

The [binary metadata reference](binary-reference.md) documents the software records that can describe some of these resources. Its schema IDs and byte lengths are not VDM, TA, ISP or PBE opcodes. The independent native encoder must not simply copy those records to a hardware command buffer.

## 5. Evidence required before implementing one native form

For every actual hardware binary record, archive the target ID/revision, exact public source or independently established observation, bit offset/width, allowed combinations, reserved masks, interpretation and source license. Include independently derived exact bytes and invalid mutations. A round trip alone tests only internal encoder/decoder agreement.

Require physical corroboration for the complete *linked* scene. For example, an RGB triangle checks three output components, interpolation, target placement and correct consumer visibility. A single uniform-color result cannot establish input interpolation. Keep changed and unchanged bytes in the oracle; label a screenshot separately from full pixel validation.

| Area | Public material present | Remaining qualification |
|---|---|---|
| USE launch field packing | public register helpers | complete independent binary USSE instruction encoder and linkage |
| PDS base field packing | public alignment codec | DATA/CODE format and complete task instruction grammar |
| VDM | semantic draw snapshot and documented resource checks | target-native primitive/index packet serialization |
| TA/ISP/PBE | functional map and scene metadata | target-native command producers and corresponding independent validator |
| MMU/IRQ | [software field lab](kernel-execution.md) | live kernel ownership, DMA, IRQ, cache and quiescence |
| Rendering and presenting | physical historical scopes in [draw](draw.md) | paired current-revision tests for every admitted profile |

The complete native encoder set is not claimed publicly here. Unknown fields remain unresolved, rather than being guessed from a different SGX generation or from a software record.
