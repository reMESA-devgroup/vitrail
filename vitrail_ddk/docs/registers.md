# Register reference and errata

This is an index of known implementation areas and a method for completing a register reference, **not an official or complete SGX register map**.

| Area | Evidence anchor | Remaining reference work |
|---|---|---|
| Identity | project physical CORE_ID/CORE_REV | confirm each silicon revision and SoC |
| Native execution | vitrail_program_registers.c and kernel/remesa_program_registers.c | licensed field/operand spec with physical verification |
| Tile/scene control | scene_control_words.h, scene_layout.h, typed scene service | complete grammar, fields, synchronization |
| GPU memory/MMU | file-owned resources and typed memory UAPI | coherency, mapping constraints, recovery for each platform |
| Display/copy | GMA500 DRM/KMS and tested native 2D copy | complete display/retirement contract across clients |
| MSVDX / MTX | outside this manual | independent documentation |

Do not mistake ioctl offsets for MMIO addresses. A source definition or read-only observation does not imply a safe writable field. For each proposed register: record name, address and address unit, hardware revision, access type, reset value **if known**, exact bit fields and allowed values, public licensed source or authorized physical observation, tested workload, positive/negative evidence, uncertainty. Do not fill unknowns with guesses.

## Observed implementation constraints

| Observation | Interpretation |
|---|---|
| R119/R125 special dimension-8 copy | software/native engine qualification issue; certified decomposition in tested route, not blanket behavior |
| R131 viewport rebase leaks exterior pixels | rejected route; precise root silicon mechanism not established |
| R132 empty scissor errno95 | frontend state-cache problem, fixed R133; not silicon erratum |
| R127 WebKit loader crash after successful render | consumer path issue under investigation, not a verified SGX fault |
| Shader TEMP/PA/SA limits in validators | admitted software path limits; do not assume general hardware limits |

A future official-style errata entry requires the exact revision, reproducible workload, expected/observed state and evidence file. Distinguish hardware behavior from bugs in the driver or frontend. Preserve negative results and do not claim all steppings share the same behavior.

## Register field qualification model

A register block is identified by its address space, byte offset and data width. A mask only describes which bits encode a field; it conveys no reset value, access permissions, reserved-bit behavior, read side effects, timing constraints or required sequence. Treat the register's software source definition and verified device access contract separately. A public Linux field definition may be shared with related devices without proving that an operation works on SGX535 rev121.

For a numerical field occupying bits 7:4, the mask is 0xf0 and a raw value v in [0,15] contributes v << 4. A host packer can reject 16 rather than truncate it. An unpacker can preserve unknown upper bits as unresolved rather than assigning them names. Such arithmetic can be proven exhaustively without any device access. Actual write sequences must be established under the real kernel owner, with the correct power state and synchronization, and are intentionally not derived from masks alone. See [public register reference](public-registers.md) and [native-field lab](kernel-execution.md).
