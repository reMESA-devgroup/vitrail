# Programmable shading and dispatch

## Compiler interfaces and failure propagation

An API shader request becomes executable only after linking succeeds, live stage inputs and outputs are resolved and the backend can allocate resources under its admitted constraints. A compiler error must prevent the native job from being issued; submitting a replacement shader that silently omits unsupported operations changes the API result and conceals the real blocker. Preserve the IR and exact diagnostic for the first rejected operation.

Uniform storage is not simply a copy of the declared source count. A vector uniform can have multiple scalar components, some components may be optimized away, and hardware storage may reserve a prefix or require special placement for state. Record the API-visible location, component width, live representation, destination semantic role and checked byte extent. Sampler bindings have their own type/layout/lifetime. Driver software maxima must not be publicized as a complete physical USSE bank map. Refer to [USSE compiler](usse.md), [PDS transport](pds.md) and [native encoder engineering](native-encoders.md) for these linked boundaries.

[Source reference](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/tile-based-deferred-rendering-index.html) · [Implementation and evidence](usse.md) · [Interactive hardware atlas](assets/hardware/index.html)

These entries describe operation-level contracts. The API and general architecture are documented separately from the bounded Vitrail implementation and actual SGX535 evidence. Hardware register/command bits are included only when already independently established; a software state name is not itself a hardware register.

## GLSL → NIR → native compiler
**Operation ID:** `nir-lowering` · **Units:** API → NIR → USSE

Preserve precision, types, control flow and shader semantics; reject unsupported operations with exact diagnostic. Vitrail uses bounded lowering, allocation and native link paths.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** Multiple physical fixture classes.

**Failure modes and oracle:** Unsupported NIR op, wrong precision, link failure. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glAttachShader`, `glBindAttribLocation`, `glCompileShader`, `glCreateProgram`, `glCreateShader`, `glDetachShader`, `glGetActiveAttrib`, `glGetActiveUniform`, `glGetAttachedShaders`, `glGetAttribLocation`, `glGetProgramInfoLog`, `glGetProgramiv`, `glGetShaderInfoLog`, `glGetShaderPrecisionFormat`, `glGetShaderSource`, `glGetShaderiv`, `glLinkProgram`, `glReleaseShaderCompiler`, `glShaderBinary`, `glShaderSource`, `glUseProgram`, `glValidateProgram`. See [complete API index](api-reference.md).

## USSE vertex shader
**Operation ID:** `vs` · **Units:** PDS → USSE → VDM

Execute transform and attribute exports (XY Z W plus varying outputs); PDS establishes input data. Maintain nonzero W and exact linked channels.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** FIRE #3, R142 physical subset.

**Failure modes and oracle:** Wrong O register linkage, bad W, vanished primitive. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## USSE fragment shader
**Operation ID:** `fs` · **Units:** ISP → USSE → TEX → PBE

Consume interpolants and sampler/constants; execute admitted arithmetic, then export color with defined precision and discard semantics.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** R135/R136 physical subsets.

**Failure modes and oracle:** Wrong RGBA, alpha, register overflow, unsupported instruction. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## PA / SA / TEMP / export roles
**Operation ID:** `register-banks` · **Units:** USSE → PDS

Model primary attributes, secondary constants, temporary and output roles; actual bank counts/encoded fields require revision-specific proof. Software limits do not equal silicon limits.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** Partial contracts; no complete ISA.

**Failure modes and oracle:** Register overlap, pressure, invalid bank. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Adds, multiplies and fused operations
**Operation ID:** `arithmetic` · **Units:** USSE → NIR

Lower typed arithmetic with the language precision and rounding contract; verify operands, modifiers, liveness and numerical boundaries.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** Selected native operations physical; complete encoding unknown.

**Failure modes and oracle:** Overflow, signedness, incorrect modifiers. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Reciprocal, square root and special functions
**Operation ID:** `special-math` · **Units:** USSE → NIR

Special math needs numeric domain, zero, sign and precision tests; R136 qualified a bounded square-root pattern, not all functions.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** Physical square-root fixture.

**Failure modes and oracle:** Incorrect reciprocal, NaN handling, TEMP inflation. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Packing, unpacking and conversion
**Operation ID:** `conversion` · **Units:** USSE → PBE → TEX

Convert normalized/integer/float or packed color with defined channel order and rounding. Use exact pixel and sentinel comparisons.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** Selected packed format fixtures.

**Failure modes and oracle:** Alpha/channel swap, saturation, off-by-one. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Predicates and control flow
**Operation ID:** `predicates` · **Units:** USSE → NIR

Conditional execution and branches must preserve side effects and derivative constraints; field encoding and register predicates remain incomplete.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** ISA gap; do not invent opcodes.

**Failure modes and oracle:** Wrong path, loop hangs, undefined derivatives. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Uniforms and literal storage
**Operation ID:** `uniforms` · **Units:** API → NIR → USSE → PDS

Link uniforms to storage, update generations and pack values within admitted bounds. Specialization must preserve value and component bits.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** R130 scalar uniform and bounded R135/R136 paths.

**Failure modes and oracle:** Invalid location, mismatched VS/FS limits, stale literal. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glGetUniformLocation`, `glGetUniformfv`, `glGetUniformiv`, `glUniform1f`, `glUniform1fv`, `glUniform1i`, `glUniform1iv`, `glUniform2f`, `glUniform2fv`, `glUniform2i`, `glUniform2iv`, `glUniform3f`, `glUniform3fv`, `glUniform3i`, `glUniform3iv`, `glUniform4f`, `glUniform4fv`, `glUniform4i`, `glUniform4iv`, `glUniformMatrix2fv`, `glUniformMatrix2x3fv`, `glUniformMatrix2x4fv`, `glUniformMatrix3fv`, `glUniformMatrix3x2fv`, `glUniformMatrix3x4fv`, `glUniformMatrix4fv`, `glUniformMatrix4x2fv`, `glUniformMatrix4x3fv`. See [complete API index](api-reference.md).

## USSE linkage and interpolation data
**Operation ID:** `varying-link` · **Units:** PDS → USSE → TA → ISP

Match producer semantic/type/component to fragment consumer; transport coefficients and modifier roles with independently checked extent.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** R136 two groups; wider cases separate.

**Failure modes and oracle:** Wrong PA assignment, missing varying, mismatched precision. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## PDS task and data records
**Operation ID:** `pds-task` · **Units:** PDS → USSE → VDM

Stage vertex/index inputs or shader constants and arrange dispatch data; validate lengths, roles, entry points and alignment. Exact instruction grammar unresolved.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** Bounded PDS transport physically paired.

**Failure modes and oracle:** Wrong program/data offset, dispatch timeout. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## USSE instruction binary reference
**Operation ID:** `usse-encoding` · **Units:** USSE

Record mnemonic, operand bank/index, mask, modifier, phase, encoding word and revision; require licensed public source and numeric/hardware proof before publishing bits.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** Partial, complete ISA unavailable.

**Failure modes and oracle:** Never treat source constants as authoritative unknown field definitions. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## PDS instruction and task descriptor reference
**Operation ID:** `pds-encoding` · **Units:** PDS

Separate code/data-store and task entry/termination; establish widths, addressing and encodings from permitted evidence. No speculative instruction stream.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** Partial, complete ISA unavailable.

**Failure modes and oracle:** Wrong data store, invalid task, unbounded execution. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Shader & PDS cache
**Operation ID:** `shader-cache` · **Units:** NIR → USSE → PDS → MMU

Key compiled programs by source IR, variant, bindings/format and ABI; retain in-flight programs and invalidate incompatible entries.

**Implementation anchor:** NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.

**Evidence / limits:** Cache ideas and scoped code; broad measurement pending.

**Failure modes and oracle:** Use-after-free, incorrect variant, stale relocations. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.
