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
