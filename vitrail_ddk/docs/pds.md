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
