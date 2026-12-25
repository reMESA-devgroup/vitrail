# USSE and shader compiler

The USSE processor executes programmable graphics shaders. The Vitrail compiler's active native contracts can be studied in the following source families (paths relative to the Gallium Vitrail directory).

| Stage | Source |
|---|---|
| NIR front end | vitrail_nir.c, vitrail_nir_uniform.c, vitrail_usse_native_nir.c |
| IR / scheduling | vitrail_shader_ir.c, vitrail_usse_ssa.c, vitrail_usse_graph.c, vitrail_usse_arithmetic.c |
| Encoding and linkage | vitrail_usse.c, vitrail_usse_native.c, vitrail_usse_native_link.c, vitrail_shader_program.c |
| Storage and export | vitrail_shader_storage.c, vitrail_fragment_body.c, vitrail_usse_fragment_color.c |
| Sampling | vitrail_usse_sample.c, vitrail_texture_state.c, vitrail_texture_descriptor.c |

The native compiler consumes NIR semantics and tracks shader inputs, literals/uniforms, temporaries, exports and admitted operations. PA describes primary input attributes; SA describes secondary inputs/constants; TEMP is the temporary register role. The source's software bounds are not a full physical register-file specification. Every emitted candidate must be validated and physically qualified before advertising a capability.

R130: scalar R32_FLOAT input accepted only under the existing experimental depthless uniform color route. SA constants specialize into literals and the retained VS/FS semantic mapping preserves the scalar bits. No change to kernel or claimed ISA capability. The fixture class physically passed; the actual application gradient had another failure. R134 and R135 subsequently qualified specialized gradient cases on physical SGX535. R136 also executed the tested square-root and two-interpolant coverage route; these are bounded fixtures, not full ISA qualification.

## ISA reference structure

For each instruction or modifier record: name, semantic operation, operand types/widths, exact encoding and masks only when independently established, evidence/licensed source, supported revision, decoder round-trip, numerical oracle including boundaries, and actual GPU output. Do not infer a full ISA from an emitter's partial operation list. Missing encoder, predicate, phase, conversion, rounding, exceptional-value or register details remain explicit unknowns.

Host/QEMU tests can verify emitted words and arithmetic but not SGX execution. Keep the known FIRE #3 reference and frozen rasterizer stable; compare a changed shader against an independent reference at the same ABI, state and framebuffer. Never increase the TEMP cap or accept CPU fragment execution merely to make an API program seem supported.

## How a shader becomes a linked stage program

A vertex or fragment shader begins as linked API-visible semantics. NIR is an intermediate representation passed through simplification, lowering and scheduling. The generated scalar operations should carry explicit types, semantic input locations and components. For a vertex shader, the transformation has at least a homogeneous position result; optional outputs must correspond to the fragment stage's input declarations. The software compiler must retain the distinction between a literal constant and a uniform slot whose value may be updated between draws.

As an illustrative compiler IR transformation, the expression `out = a * b + c` might become two nodes, a multiplication and an addition, with a temporary for the intermediate result. Contracting to fused multiply-add is not always equivalent: one rounding of the fused operation may differ from rounding each separate operation. A compiler must obey the source representation's precision and contraction constraints before selecting any native arithmetic form. The numerical operation name does not assign a machine opcode or operand range.

Liveness begins when a value is defined and continues through its final use. In a linear schedule, suppose v0 is used by instructions 1 and 5, v1 is used only by instruction 2, and v2 is defined after instruction 2. If v1 is dead before v2 becomes live, their temporary can be reused. It is incorrect to reuse v0 while instruction 5 still needs it. With a texture operation, a result may be pending on a hardware channel rather than immediately available at the issue instruction. The scheduler must preserve that hazard in addition to ordinary scalar dependencies. A host record saying a sample was emitted is not evidence that the data is ready for the next instruction.

The public software reference includes a shader storage model that immutably retains bytes and stage metadata, and a separate checked register codec described in [native encoder engineering](native-encoders.md). Those can be built without any executable native shader body. The native USSE binary grammar remains a separate research boundary.

## Registers, precision and data visibility

PA, SA and TEMP refer to distinct operand roles in the software model: stage inputs, secondary attributes, and allocated working values. Shader outputs have logical semantics even when the physical result register lies in a particular instruction bank. The linker must map both ends of every live interface; an input bound to the wrong interpolant can lead to smooth but incorrect colors, so comparison of only constant inputs is inadequate.

A numeric API precision is independent of the internal register-bank width. For ES shaders the advertised precision must follow the [GLSL ES 1.00 specification](https://registry.khronos.org/OpenGL/specs/es/2.0/GLSL_ES_Specification_1.00.pdf), not be inferred from a 32-bit register field. Test scalar arithmetic around zero, sign changes, small magnitudes, large representable magnitudes, and conversion boundaries. For approximation instructions such as reciprocal or square root, characterize numerical error within the exact admitted operand domain. A shader producing infinity or NaN at a singular point must not be treated as an arbitrary exact-value test unless the applicable semantics define it.

The older physical R136 result for a selected square-root route provides evidence for that specific linked program on its paired build. It does not establish every exceptional floating-point condition, vector modifier, instruction predicate or operand bank. An independently sourced full ISA needs each opcode family and legal combination specified with precise byte values; unknown fields cannot be filled with the IR opcode number or the public code-base register selector.
