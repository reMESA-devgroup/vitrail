# DDK implementation completeness

I use this matrix to make it clear which parts of a driver another developer can implement from the DDK today. "Partial" is a real engineering gap, not a hidden implementation promise.

| Component | Available in this handbook | Missing target-specific contract / next acceptance gate |
| --- | --- | --- |
| Mesa/Gallium | Design, resource/state responsibilities, documented APIs | Full public Vitrail implementation and actual application regression |
| GEM/resource model | Published host resource fixtures and lifecycle interface, public Linux definitions | Engine MMU, cache, pin/release, isolation and physical recovery validation |
| DRM/UAPI | Selected historical records and precise scene metadata | Complete paired, reviewed production wire/API and validator implementation |
| USSE ISA | Narrow historical MOV/SMP numeric fields | Complete target binary spec, register banks, control flow, scheduling, precise effect tests |
| PDS | Public launch-register fields, exact historical bounded carrier sizes | Target instruction/descriptor grammar and all data/task/interpolation variants physically qualified |
| Register reference | 617 target-header records; 26 identical cross-source offsets | Complete TA/ISP/PBE fields, reset/access semantics, permitted masks, target sequencing |
| TA, ISP, PBE | Software resource and command-section grammar | Actual SGX packet layouts, counts, operand fields, relocation rules, depth/packing behavior |
| 2D | Public upstream literal block headers, rectangle/stride fields, source call-site | Complete independent validated runtime path across supported formats/states |
| Errata | Published revision selection and named flag usage | Independent triggering symptoms, safe workaround and regression evidence |
| MSVDX | Separate public PSB sources and detailed video reference | Remaining message/state encodings and verified lifetime/integration |
| Xorg, EGL, Wayland | Architecture, export/acquire/release contracts | End-to-end accelerated desktop and safe display retirement |
| Sync and recovery | Fence/resource state and public MMU/interface references | Physical stop/reset proofs, multi-client recovery, suspend/resume and retained-resource release |

## Priority for filling this DDK

1. **VDM/TA/ISP/PBE binary grammar:** publish the actual hardware field ledger, with opcodes, lengths, reserved bits, ownership and relocation, separately from software metadata. The [R140 byte-level software grammar](../docs/binary-reference.md) is available; complete hardware encoding is not yet established.
2. **USSE complete ISA:** register banks, predicates, modifiers, every legal instruction form, scheduling and semantic tests.
3. **PDS ISA and task descriptors:** data-store, operands, task words, DMA/dispatch and completion.
4. **GPU initialization, MMU and sequencing:** verified public source, exact revision and bounded ownership/power/reset/mapping contracts.
5. **Synchronization and recovery:** native completion, fences, resource retirement, isolation, reset and suspend/resume.
6. **Reproducible fixtures:** exact audited command bytes, relocation manifest, input and expected physical outputs, independent RGBA/Z24 oracles, negative cases and repeated runs.

Each priority requires pinned source and licensing evidence and actual target qualification. A new capability must not be announced merely after a host encoder test.

This first reference is substantially more implementable than the architecture diagram alone, but it is **not yet a complete SGX535 DDK**. I intentionally leave unsupported fields open rather than making this look like a vendor hardware specification.

[Back to reference index](README.md)
