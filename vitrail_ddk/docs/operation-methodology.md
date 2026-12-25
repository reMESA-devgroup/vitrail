# Operation catalog: evidence and implementation methodology

The 122 operation entries share one methodology rather than repeating identical caveats after every paragraph. Each entry includes individual behavior, an exact public source or architectural chapter, a worked numerical or software-contract example, an operation-specific verification strategy and existing evidence scope. IDs, functional-unit relations, API symbols, graph counts and prior historical scope labels are preserved.

## What each record means

- **Operation and units:** conceptual data dependencies from the API through driver and hardware blocks. This is not an observed hardware timing trace.
- **Published source:** the linked file is present in Vitrail's public review selection and the named function or structure was checked in its contents. The anchor can be a software helper or admission model, not necessarily a complete implementation of the whole operation.
- **Architecture reference:** the independent hardware/API or Vitrail engineering chapter explains requirements; no runnable target implementation is implied if an exact source anchor is unavailable.
- **Worked example:** analytical arithmetic or a software-contract example, not a measurement unless explicitly described as historical evidence. Numerical examples are deliberately simple enough to reproduce independently.
- **Verification strategy:** an operation-specific proposed test and acceptance boundary. A suggested test is not a claim that it has run.
- **Evidence scope:** the already recorded historical qualification, limited to its paired revision and workload. Host and i386/QEMU are not physical execution; a hardware receipt does not prove exact pixels or actual presentation.

The API list is a lexical grouping of Khronos identifiers, not an observed driver call graph. Use the original [Khronos GL registry](https://registry.khronos.org/OpenGL/) and [GLES2 specification](https://registry.khronos.org/OpenGL/specs/es/2.0/es_full_spec_2.0.pdf) to determine API obligations. The public [Linux v5.10 GMA500](https://github.com/torvalds/linux/tree/v5.10/drivers/gpu/drm/gma500) numerical definitions and documented software behavior inform the known field codecs. Imagination's public [TBDR overview](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/tile-based-deferred-rendering-index.html) explains functional architecture, not a complete SGX535 binary specification. Existing repository notices and source provenance still apply. No unverified native word is invented here.

## Reproduction workflow

1. Find a precise operation by stable ID or API name, and open its source anchor.
2. Reproduce the analytical worked example in an independent reference and generate distinctive inputs with boundary/negative cases.
3. Run the actual published source checks relevant to the operation. Preserve implementation/build identity, output, refusal reasons and ABI.
4. Independently qualify native execution on the exact target using real retirement, whole-target comparison, unaffected sentinel ranges and correct consumer visibility when appropriate.
5. Record separate outcomes for rejected, unsupported, failed, host-only, QEMU, physically qualified and actually presented cases. Do not inflate advertised capabilities or erase a safety guard merely to pass.

From the repository root:

~~~sh
python3 vitrail_ddk/tools/render_operation_catalog.py
python3 vitrail_ddk/tools/ddk_query.py --check
python3 vitrail_ddk/tools/operation_examples.py
python3 vitrail_ddk/tools/ddk_query.py scissor
python3 vitrail_ddk/tools/ddk_query.py mmu --json
sh vitrail_ddk/tools/native-field-lab.sh
sh vitrail_ddk/tools/driver-lab.sh
~~~

The curator retains the original 122 IDs. It validates each source file and symbol, rejects missing detail records and generates chapter anchors, CLI data and atlas JSON from the same curated definitions. The exact-rational examples script independently checks 43 numerical examples from the manual; this neither renders an image nor accesses the GPU. These integrity tests are not tests of a GPU.

## Native grammar boundary

When the independent source record cannot establish SGX535 machine instructions or actual VDM/TA/ISP/PBE command words, the appropriate result is an explicitly bounded engineering contract. Do not assign undocumented register values, reinterpret a software schema ID as a native opcode, infer hardware limits from C arrays or assume a later core's encoding is compatible. Keep unknown fields and state transitions visible so that a contributor can independently verify them.

For actual implementation begin with [native encoding](native-encoders.md), [kernel execution](kernel-execution.md), [drawing](draw.md), [ISP/PBE](isp-pbe.md), and [bring-up](bringup-manual.md).

