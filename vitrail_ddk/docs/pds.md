# PDS and vertex transport

The Programmable Data Sequencer stages shader inputs and dispatch. Vitrail has bounded data/dispatch emitters and typed resources, not a complete public PDS ISA.

| Function | Source family |
|---|---|
| Descriptor/data stream construction | vitrail_pds.c, vitrail_pds_structure.c |
| Native setup | vitrail_native_static_pds.c |
| Prefetch contract | vitrail_pds_prefetch.c, vitrail_prefetch_proof.c |
| Vertex-semantic linking | vitrail_native_draw_plan.c, vitrail_usse_native_link.c |
| Texture state | vitrail_texture_binding.c, vitrail_texture_descriptor.c |
| Validation | include/remesa/native_use_validate.h, native_multivarying_contract.h, native_coverage_packet.h |

Record vertex component count/type, offset/stride, buffer index and ownership, byte span and input/output mappings; construct typed dispatch records. The R130 scalar input advancement does not prove all formats or arbitrary vertex shapes. The software program must respect both the validated packet layout and hardware constraints; the kernel independently checks the transport envelope.

A real PDS reference needs instruction formats, operands, data-store layout, descriptor fields, transfer operations, shader entry and completion semantics, alignment, heap/address rules and revision behavior. Unverified fields are not filled in by speculation. Use small controlled vertex/fragment workloads and verify the produced pixels; a matching PDS size in host is insufficient.

## Qualification sequence

1. Record the reference vertex buffer and VS output.
2. Verify host bounds and semantic packing, then encode/decode and negative cases.
3. Run i386/QEMU for ABI and frontend callback.
4. Execute a minimal actual scene under the native-only gate.
5. Check all expected pixels/attachment values and untouched sentinel regions, retire correctly.
6. Retain source hash, exact record layout and physical result before broadening supported inputs.

## Byte ranges and rate changes

The data sequencer boundary translates declared data-source semantics into the transfer/launch contract consumed by the programmable engine. Vertex-rate data changes per fetched vertex, whereas constants may remain invariant across a whole draw. A fragment-stage input may instead depend on interpolated geometry. Treat these as distinct rates in the link plan so that constants are not accidentally advanced with vertices and input data is not re-used across unrelated invocations.

For a 32-byte position/color vertex and three vertices, an interleaved transfer source needs 96 initialized bytes. If the linked stage consumes only the position, its element size is 16 but its input stride is still 32: the final read spans bytes 64 through 79. A packed stream with 16-byte stride would instead address the color of vertex zero in the second step. This distinction must be preserved explicitly, not guessed from the total BO size.

A native PDS encoder also needs the exact interpretation of its DATA and CODE regions, source/data-store addressing, control-flow and termination. A relocation must record which already retained allocation it references, the offset, exact accessed size and the expected destination usage. Validate the full access footprint before packing the resolved address. A planner must reject overlapping writable and executable objects where the admitted profile requires immutable code.

The public numerical helper exposes the PDS_EXEC_BASE and USE base-address representation. PDS base address alignment is 2^20 bytes in the public field description; base alignment is not instruction, descriptor, or vertex-buffer alignment. Keep each separately validated. The new [host launch and MMU field lab](kernel-execution.md) exercises only those numerical helpers; it does not emit any DATA/CODE program. A correct linkage requires a subsequently established target instruction grammar and a real hardware execution test.
