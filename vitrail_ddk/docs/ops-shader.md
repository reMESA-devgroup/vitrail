# Programmable shading and dispatch

## Compiler interfaces and failure propagation

An API shader request becomes executable only after linking succeeds, live stage inputs and outputs are resolved and the backend can allocate resources under its admitted constraints. A compiler error must prevent the native job from being issued; submitting a replacement shader that silently omits unsupported operations changes the API result and conceals the real blocker. Preserve the IR and exact diagnostic for the first rejected operation.

Uniform storage is not simply a copy of the declared source count. A vector uniform can have multiple scalar components, some components may be optimized away, and hardware storage may reserve a prefix or require special placement for state. Record the API-visible location, component width, live representation, destination semantic role and checked byte extent. Sampler bindings have their own type/layout/lifetime. Driver software maxima must not be publicized as a complete physical USSE bank map. Refer to [USSE compiler](usse.md), [PDS transport](pds.md) and [native encoder engineering](native-encoders.md) for these linked boundaries.

[Primary domain reference](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/tile-based-deferred-rendering-index.html) · [Domain implementation background](usse.md) · [Evidence and source methodology](operation-methodology.md) · [Interactive hardware atlas](assets/hardware/index.html)

<a id="op-nir-lowering"></a>
## GLSL → NIR → native compiler
**Operation ID:** `nir-lowering` · **Units:** API → NIR → USSE

Lower API-linked shader semantics into the project IR without assigning native opcode numbers to IR enums. Preserve types, input semantics, control flow and output role; unhandled operations must fail explicitly.

**Published source:** [vitrail-3D/vitrail_shader_ir.c · remesa_shader_ir_lower](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_shader_ir.c).

**Worked example:** The scalar expression out=a×b+c has multiply/add dependencies; replacing it by a fused operation can change rounding and must obey the permitted precision contract.

**Verification strategy:** Run test_shader_ir.c for matching semantic patterns and rejected operations, then compare real output for the exact native linked shader.

**Evidence scope:** Multiple physical fixture classes.

**Related API entries:** `glAttachShader`, `glBindAttribLocation`, `glCompileShader`, `glCreateProgram`, `glCreateShader`, `glDetachShader`, `glGetActiveAttrib`, `glGetActiveUniform`, `glGetAttachedShaders`, `glGetAttribLocation`, `glGetProgramInfoLog`, `glGetProgramiv`, `glGetShaderInfoLog`, `glGetShaderPrecisionFormat`, `glGetShaderSource`, `glGetShaderiv`, `glLinkProgram`, `glReleaseShaderCompiler`, `glShaderBinary`, `glShaderSource`, `glUseProgram`, `glValidateProgram`. See the [core API index](api-reference.md).

<a id="op-vs"></a>
## USSE vertex shader
**Operation ID:** `vs` · **Units:** PDS → USSE → VDM

The vertex-layout query identifies admitted semantic inputs and component mapping. The native VS must produce correct clip position and linked exports; a projected host triangle alone does not cover vertex instruction generation.

**Published source:** [vitrail-3D/vitrail_shader_ir.h · remesa_shader_ir_vertex_layout](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_shader_ir.h).

**Worked example:** A transform with x'=2x+0.25 maps input x=0.25 to 0.75 before homogeneous division; a constant-position shader would fail that geometry-dependent test.

**Verification strategy:** Use varying positions, transform constants and color export, comparing moved silhouette and interior interpolation. Preserve the FIRE #3 reference.

**Evidence scope:** FIRE #3, R142 physical subset.

<a id="op-fs"></a>
## USSE fragment shader
**Operation ID:** `fs` · **Units:** ISP → USSE → TEX → PBE

The fragment-color semantic query is a bounded software representation. A native fragment program consumes linked interpolants, literals and sampler results, and writes the correct target channel layout.

**Published source:** [vitrail-3D/vitrail_shader_ir.h · remesa_shader_ir_fragment_color](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_shader_ir.h).

**Worked example:** If input color (0.2,0.6,1.0) is multiplied by 0.5, ideal output RGB=(0.1,0.3,0.5); an alpha constant is separate.

**Verification strategy:** Use nonuniform fragment inputs and compare each output channel, preserving unchanged exterior and depth. Selected R135/R136 physical fixtures do not establish arbitrary shaders.

**Evidence scope:** R135/R136 physical subsets.

<a id="op-register-banks"></a>
## PA / SA / TEMP / export roles
**Operation ID:** `register-banks` · **Units:** USSE → PDS

Distinguish operand roles PA/SA/TEMP from code-base bank selectors and logical stage output. Public code-base field representation does not supply operand addressing, physical bank widths or instruction register rules.

**Published source:** [vitrail_ddk/reference/helpers/vitrail_program_registers.h · remesa_use_base_fields](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_ddk/reference/helpers/vitrail_program_registers.h).

**Worked example:** The code-base numerical register selector can describe bank 3, while a shader's temporary value t3 is a completely different namespace. Do not serialize one into the other.

**Verification strategy:** Test launch-field arithmetic with the public helpers and independently qualify operand bank semantics using distinct input/constant/temp values. No full operand map is published.

**Evidence scope:** Partial contracts; no complete ISA.

<a id="op-arithmetic"></a>
## Adds, multiplies and fused operations
**Operation ID:** `arithmetic` · **Units:** USSE → NIR

The typed IR enumerates semantic operations, not hardware opcodes. Compiler scheduling must preserve producer/consumer dependencies and numerical rules for separate versus fused operations.

**Published source:** [vitrail-3D/vitrail_shader_ir.h · remesa_ir_op](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_shader_ir.h).

**Worked example:** Example multiply 0.25×0.5=0.125, then add 0.125 = 0.25; choose nontrivial values near rounding boundaries to distinguish fused and separate cases.

**Verification strategy:** Use independent arithmetic reference vectors, test sign and precision boundaries, then match native output. A successful IR validation is not ISA admission.

**Evidence scope:** Selected native operations physical; complete encoding unknown.

<a id="op-special-math"></a>
## Reciprocal, square root and special functions
**Operation ID:** `special-math` · **Units:** USSE → NIR

Special arithmetic often uses approximations with constrained numerical domains and dependency behavior. Record the exact supported form and exceptional-value semantics without inferring a particular hardware opcode from the operation name.

**Architecture reference:** [usse.md](usse.md).

**Worked example:** For x=4, sqrt(x)=2 and inverse sqrt=0.5; x=0 or negative inputs require the API's permitted results and cannot inherit the same finite-domain oracle.

**Verification strategy:** Historical R136 square-root scope is a starting point. Test powers of four and intermediate finite values before special/exceptional cases; record observed error tolerance.

**Evidence scope:** Physical square-root fixture.

<a id="op-conversion"></a>
## Packing, unpacking and conversion
**Operation ID:** `conversion` · **Units:** USSE → PBE → TEX

Packing and unpacking transfer numerical values between types and physical format layout. Saturation, truncation and rounding are distinct policies; BGRA byte ordering is not a shader swizzle opcode.

**Architecture reference:** [memory-formats.md](memory-formats.md).

**Worked example:** Ideal UNORM8 nearest conversion of 0.25 is 64; logical RGBA (64,128,192,255) occupies byte sequence C0 80 40 FF in BGRA8.

**Verification strategy:** Use endpoints, half-way values and differently colored channels across upload, shader output and readback. Do not generalize packed-format tests to arbitrary conversion instructions.

**Evidence scope:** Selected packed format fixtures.

<a id="op-predicates"></a>
## Predicates and control flow
**Operation ID:** `predicates` · **Units:** USSE → NIR

A predicate must suppress the selected operation's result and applicable side effects when disabled. Conditional control flow has distinct program-order/merge rules; the target machine selectors and encoding are not independently established.

**Architecture reference:** [native-encoders.md](native-encoders.md).

**Worked example:** A semantic select p?7:3 returns 7 for true and 3 for false. For a conditional write, previously initialized value 3 must survive when p is false.

**Verification strategy:** Test both branches, nested conditions and data-dependent values; compare termination and output on the actual target only after encoding is established.

**Evidence scope:** ISA gap; do not invent opcodes.

<a id="op-uniforms"></a>
## Uniforms and literal storage
**Operation ID:** `uniforms` · **Units:** API → NIR → USSE → PDS

Uniform API locations, scalar components, live values and secondary storage have different representations. The linker must account for reserved/prefix fields and disallow an out-of-range update while preserving valid neighbors.

**Published source:** [vitrail-3D/vitrail_nir_uniform.h](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_nir_uniform.h).

**Worked example:** Three vec4 uniforms represent 12 scalar values or 48 bytes if stored as raw 32-bit scalars; hardware SA packing may add other state and is not inferred from this count.

**Verification strategy:** Change one component per draw with distinct neighboring uniforms and compare native output, then check unsupported indexing and resource pressure. R130 scalar scope is bounded.

**Evidence scope:** R130 scalar uniform and bounded R135/R136 paths.

**Related API entries:** `glGetUniformLocation`, `glGetUniformfv`, `glGetUniformiv`, `glUniform1f`, `glUniform1fv`, `glUniform1i`, `glUniform1iv`, `glUniform2f`, `glUniform2fv`, `glUniform2i`, `glUniform2iv`, `glUniform3f`, `glUniform3fv`, `glUniform3i`, `glUniform3iv`, `glUniform4f`, `glUniform4fv`, `glUniform4i`, `glUniform4iv`, `glUniformMatrix2fv`, `glUniformMatrix2x3fv`, `glUniformMatrix2x4fv`, `glUniformMatrix3fv`, `glUniformMatrix3x2fv`, `glUniformMatrix3x4fv`, `glUniformMatrix4fv`, `glUniformMatrix4x2fv`, `glUniformMatrix4x3fv`. See the [core API index](api-reference.md).

<a id="op-varying-link"></a>
## USSE linkage and interpolation data
**Operation ID:** `varying-link` · **Units:** PDS → USSE → TA → ISP

Stage linkage identifies semantic location, component, precision and interpolation role. A fragment stage must consume the matching vertex export; a constant color cannot reveal a swapped varying lane.

**Published source:** [vitrail-3D/vitrail_shader_ir.h · remesa_shader_ir_vertex_input](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_shader_ir.h).

**Worked example:** Two varyings at logical locations 0,1 containing (0.2,0.8) and (0.9,0.1) must not be exchanged; a shader calculating their difference exposes incorrect mapping.

**Verification strategy:** Use unique components per vertex, two independently changing varying groups, check perspective interpolation and incorrect linkage refusal. R136 is limited to its physical pairing.

**Evidence scope:** R136 two groups; wider cases separate.

<a id="op-pds-task"></a>
## PDS task and data records
**Operation ID:** `pds-task` · **Units:** PDS → USSE → VDM

Separate retained PDS DATA and CODE from the linked USE entry plan. Task interpretation includes input transfer, destination semantics, ordering and actual dispatch; register base arithmetic supplies no task instruction grammar.

**Architecture reference:** [native-encoders.md](native-encoders.md).

**Worked example:** A three-vertex interleaved position/color array at 32-byte stride has 96 initialized bytes. Position-only fetches at offsets 0,32,64 with size 16 end at 80, not 48.

**Verification strategy:** Compare actual transferred vertex outputs and exact native job evidence for a verified task; detect stride mismatch using distinct colors in intervening bytes.

**Evidence scope:** Bounded PDS transport physically paired.

<a id="op-usse-encoding"></a>
## USSE instruction binary reference
**Operation ID:** `usse-encoding` · **Units:** USSE

The public helper packs the numerical USE base register using a documented historical CPU packing operation. This is a checked launch register codec, not a machine ISA encoder; complete opcode/modifier forms remain unresolved.

**Published source:** [vitrail_ddk/reference/helpers/vitrail_program_registers.h · remesa_use_base_pack_address](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_ddk/reference/helpers/vitrail_program_registers.h).

**Worked example:** Synthetic 128-byte aligned base 0x10000 becomes raw address field 0x200, vertex data-master value zero. The full shader body and task control are absent.

**Verification strategy:** Run native-field-lab.sh and reference/helpers/check.sh; both host arithmetic only. Require an independently sourced instruction form, exact golden words and physical output for future qualification.

**Evidence scope:** Partial, complete ISA unavailable.

<a id="op-pds-encoding"></a>
## PDS instruction and task descriptor reference
**Operation ID:** `pds-encoding` · **Units:** PDS

The public execution-base codec admits an address aligned to the documented 1 MiB base field. The actual PDS program alignment, DATA/CODE structure and task opcodes cannot be derived from that base-field success.

**Published source:** [vitrail_ddk/reference/helpers/vitrail_program_registers.h · remesa_pds_base_pack](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail_ddk/reference/helpers/vitrail_program_registers.h).

**Worked example:** 0x00100000 is an aligned synthetic base; 0x00100001 is not. Neither value establishes a fetched or executable PDS image.

**Verification strategy:** Run launch helper positive/negative cases and preserve unchanged output on refusal. A separate physical PDS task corpus needs verified bytes, source semantics and completion.

**Evidence scope:** Partial, complete ISA unavailable.

<a id="op-shader-cache"></a>
## Shader & PDS cache
**Operation ID:** `shader-cache` · **Units:** NIR → USSE → PDS → MMU

The immutable storage API owns candidate bytes and linkage metadata; a cache key must cover every relevant shader/link/layout/profile identity rather than only source pointer. Candidate storage is not executable admission.

**Published source:** [vitrail-3D/beta-core/vitrail_shader_storage.h · remesa_shader_storage_create](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_shader_storage.h).

**Worked example:** If programs P and Q share VS but use distinct FS sampler layouts, their compiled fragment/task cache identities must differ. Mutating the original input after storage creation must not change retained bytes.

**Verification strategy:** Run test_shader_storage.c for immutable copies, references, range and validation. Then compare cold/warm timings with identical paired hardware workloads and no stale program reuse.

**Evidence scope:** Cache ideas and scoped code; broad measurement pending.
