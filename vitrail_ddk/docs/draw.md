# Draw: from a GL call to a native SGX535 image

<figure class="ddk-embed">
<iframe loading="lazy" title="Draw pipeline explorer" src="assets/hardware/draw.html"></iframe>
<figcaption>Draw pipeline explorer · <a href="assets/hardware/draw.html">Open standalone view</a></figcaption>
</figure>

For implementation work, follow the [native encoder engineering](native-encoders.md) chapter and [kernel execution and presentation](kernel-execution.md) chapter. Their host field lab verifies the published numerical boundaries, not native draw execution.

**Vitrail engineering reference | SGX535 revision 121 | 25 December 2026**

[Open the interactive draw explorer](assets/hardware/draw.html) · [3D operation index](ops-3d.md) · [Shader reference](usse.md) · [Binary metadata](binary-reference.md)

This chapter follows one draw from application state to hardware execution, attachment stores and visible presentation. It describes the architecture, Vitrail's implementation families, bounded physical evidence and what still needs to be established. It does not claim a complete executable register/ISA reference, a clean-room certification, or Khronos conformance. The design is centered on Poulsbo's SGX535, not SGX544 or later PowerVR cores.

## 1. Draw is a transaction, not just an instruction

A draw consumes a snapshot of application state: topology, vertex attributes, index range, vertex and fragment programs, uniforms, samplers, viewport, scissor, depth/stencil, blend and framebuffer attachments. Each referenced allocation must remain valid for every stage that accesses it. It produces new contents in a target and an execution outcome; publishing those contents is a separate operation.

~~~mermaid
flowchart TD
 API["glDrawArrays / glDrawElements"] --> ST["Mesa state tracker → Gallium draw_vbo"]
 ST --> A["Validate immutable draw state"]
 A --> IR["NIR → semantic IR → native stage plan"]
 A --> M["Resource roles, extents, generations"]
 IR --> S["Typed shader and PDS records"]
 M --> K["Paired DRM scene submission"]
 S --> K
 K --> VDM["VDM: primitive/index dispatch"]
 VDM --> PDS["PDS: input transfer and shader tasks"]
 PDS --> VS["USSE: vertex processing"]
 VS --> MTE["MTE: geometry setup"]
 MTE --> TA["TA: tiles and parameter memory"]
 TA --> ISP["ISP: coverage / visibility / depth"]
 ISP --> FS["PDS + USSE + texture sampling"]
 FS --> PBE["PBE: target store"]
 PBE --> FIN["Native retirement + visibility"]
 FIN --> CON["Readback / next draw / 2D / display"]
~~~

This is a functional dependency map, not a hardware timing diagram; the exact overlap, ordering and event sequencing depend on admitted state and the native revision.

| Boundary | Consumes | Produces | Failure that must stop progression |
| --- | --- | --- | --- |
| API / Gallium | Current GL state, buffers | Checked draw description | Wrong topology, missing binding, unsupported combination |
| Compiler | Typed shader semantics | Candidate VS/FS, linkage, PDS plan | Unknown operation, resource pressure, invalid linkage |
| Resource binding | BO identities and ranges | Authorized GPU addresses and typed roles | Stale generation, out-of-range access, alias |
| Kernel submission | Typed scene metadata and owned objects | Accepted hardware work or explicit rejection | Missing ownership, invalid grammar, busy engine |
| GPU | Valid commands and data | Target stores and observable completion | Fault, missing completion, incorrect pixels |
| Presentation | Retired, visible target | Consumer-visible image | Bad pixmap/format, unsynchronized consumer, stale frame |

## 2. A reproducible RGB triangle

The following standard GLES2 workload is a reference application, not a native SGX instruction program. It needs a successfully initialized GLES context and complete FBO or window drawable. Use a 64x64 RGBA8 target to start. The positions produce a right triangle inside the viewport; no texture, blending, stencil or depth is required for this example.

~~~glsl
// Vertex shader
attribute vec4 aPosition;
attribute vec3 aColor;
varying mediump vec3 vColor;
void main() {
    gl_Position = aPosition;
    vColor = aColor;
}
~~~

~~~glsl
// Fragment shader
precision mediump float;
varying mediump vec3 vColor;
void main() {
    gl_FragColor = vec4(vColor, 1.0);
}
~~~

~~~c
/* Each vertex: clip XYZW then RGB; 7 floats / 28 bytes. */
static const float vertex[3][7] = {
    {-0.5f,-0.5f,0.0f,1.0f, 1.0f,0.0f,0.0f},
    { 0.5f,-0.5f,0.0f,1.0f, 0.0f,1.0f,0.0f},
    {-0.5f, 0.5f,0.0f,1.0f, 0.0f,0.0f,1.0f}
};
static const unsigned short index[3] = {0,1,2};

glUseProgram(program);
glViewport(0,0,64,64);
glDisable(GL_DEPTH_TEST);
glDisable(GL_STENCIL_TEST);
glDisable(GL_BLEND);
glDisable(GL_CULL_FACE);
glDisable(GL_SCISSOR_TEST);
glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
glClearColor(0.0f,0.0f,0.0f,1.0f);
glClear(GL_COLOR_BUFFER_BIT);

glBindBuffer(GL_ARRAY_BUFFER,vbo);
glBufferData(GL_ARRAY_BUFFER,sizeof(vertex),vertex,GL_STATIC_DRAW);
glVertexAttribPointer(pos,4,GL_FLOAT,GL_FALSE,28,(void *)0);
glVertexAttribPointer(col,3,GL_FLOAT,GL_FALSE,28,(void *)16);
glEnableVertexAttribArray(pos);
glEnableVertexAttribArray(col);

glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(index),index,GL_STATIC_DRAW);
glDrawElements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,(void *)0);
~~~

The API data footprint is 84 bytes for vertices and six for indices. The admitted Vitrail native path may repack these into a supported hardware layout with explicit padding/roles; the C array stride is not a declaration of a PDS descriptor. No raw GPU address is supplied by the application. The shader pair, clear color, target format, dimensions and chosen state are part of the expected-result fixture.

## 3. GL frontend and Gallium state

The frontend resolves the bound program, VBO/IBO, active vertex array and attachment state. For an indexed draw, validate index type, count and byte range; determine the referenced vertex elements, signed bias where the API permits it and vertex attribute extent. Non-indexed draws use a checked consecutive range. No-op counts, undersized buffers, incomplete framebuffers and unsupported state must be handled according to the API.

A typical Vitrail starting point is the Gallium draw callback and native route selection in the software families below. These paths describe the development tree, not a claim that every file is published.

| Software role | Implementation anchor |
| --- | --- |
| Screen/context and callbacks | vitrail_screen.c, vitrail_screen.h |
| Primitive/draw metadata | vitrail_draw.c, draw_packet.c, vitrail_hre_index.h |
| Draw plan and linked state | vitrail_native_draw_plan.c, vitrail_usse_native_link.c |
| Shader front end | vitrail_nir.c, vitrail_nir_uniform.c, vitrail_shader_ir.c |
| Views and sampler metadata | vitrail_texture_binding.c, vitrail_sampler_state.c |
| Resource layout and transfer | vitrail_resource_layout.h, vitrail_linux_memory.c |
| Attachment lifetime | vitrail_render_pass.c, vitrail_render_target.c |
| Native backend | vitrail_persistent.c and paired kernel scene service |

The [Beta 1.0 public source review](https://github.com/reMESA-devgroup/vitrail/tree/vitrail-ng/vitrail-3D/beta-core) contains the portable contracts and some Gallium metadata modules. Native producers with unresolved origins remain separate from the published source. The implementation must not silently switch to software rasterization to make a rejected native state appear to work.

## 4. Vertex input, VDM and PDS

The Vertex Data Master (VDM) dispatches primitive work. The Programmable Data Sequencer (PDS) prepares data movement and shader task inputs. Broadly, checked vertex and index bindings, a topology and stage task controls determine the submitted geometry. An exact SGX535 VDM opcode grammar and complete PDS instruction/task grammar are still incomplete in this public reference.

For each element, calculate the address span from the binding offset, stride, component width, element size and referenced indices. A valid range must be checked independently of whether a fetch was previously seen in a successful draw. All reads refer to live mappings authorized by the kernel's allocation and context identities. Do not infer valid physical or GPU address ranges from a userspace pointer.

For the example, the position and color are distinct logical attributes within a 28-byte source vertex. A native repacking decision must maintain the same XYZW and RGB values. Input placement, output linkage and resource layout must agree with the shader compiler.

### Primitive assembly

| Mode | Semantic construction | Important edge cases |
| --- | --- | --- |
| TRIANGLES | Independent groups of three | Incomplete trailing group, degenerate zero-area triangle |
| TRIANGLE_STRIP | Adjacent groups, alternating orientation | Winding, degenerates, primitive restart where available |
| TRIANGLE_FAN | Fixed first vertex, ordered adjacent pairs | Shared center and provoking vertex behavior |
| LINES / LINE_STRIP / LINE_LOOP | Independent or connected segments | Clip endpoints, width, junctions and coverage rules |
| POINTS | One vertex per point | Point size, clip rules, point coordinates |

Converting points/lines into triangles can be an implementation strategy but it is not native hardware point/line validation. Vitrail's expanded cases are bounded experiments; it does not claim every native topology works. See [geometry operations](ops-3d.md) and [PDS](pds.md).

## 5. USSE execution and shader linkage

USSE is the programmable shader execution unit. Vitrail translates admitted NIR into a host-semantic IR and constructs native candidates for the vertex/fragment stages. PA, SA and TEMP denote primary input, secondary input/constant and temporary roles in the studied implementation, not a complete published register-file specification.

A compiler must preserve the operation's type, swizzle, source/destination widths, output lane and numerical semantics. Stage scheduling, native register assignment, instructions, task modes and termination have to be verified together. An immutable shader storage object holds candidate bytes; its existence does not make those bytes executable.

In the example the vertex stage forwards clip-space position and RGB. The fragment program consumes three linked interpolated components and writes RGBA. To qualify a new operation, change only one semantic variable (e.g., one multiply rather than a new blend configuration) and compare actual output with an independent reference.

See [USSE](usse.md) and [shader and dispatch operations](ops-shader.md) for the detailed feature catalog.

## 6. MTE: clipping, viewport and orientation

The geometry setup stage consumes clip-space positions. For a standard OpenGL clip volume, -w <= x, y, z <= w. Clipping must happen before dividing by w; newly generated clip vertices need consistent attribute interpolation. Perspective division maps clip xyz to NDC xyz/w. The viewport applies scale and translation:

~~~text
xwin = viewport_x + (x_ndc + 1) * viewport_width  / 2
ywin = viewport_y + (y_ndc + 1) * viewport_height / 2
zwin = near + (z_ndc + 1) * (far - near) / 2
~~~

For the 64x64 example with default depth range, the window vertices are (16,16), (48,16) and (16,48). Their depth is 0.5. This uses conventional GL lower-left window coordinates; a top-down image capture must be explicitly reoriented for comparison. Changing viewport origin and clipping are distinct from changing scissor.

Face orientation follows the transformed winding and configured front-face rule. Account for axis reflection when converting between coordinate conventions. Scissor is a rectangular sample-coverage restriction, not a modified viewport or arbitrary geometry crop.

## 7. TA and DPM: tiles, parameter storage and scene dependencies

PowerVR uses a tile-based deferred architecture. The Tile Accelerator bins geometry into screen regions, emitting scene/parameter lists. DPM manages the storage consumed by the scene. The tiler must have a bounded, owned parameter-memory allocation and matching mapping state; reusing or freeing it before the GPU finishes can corrupt later scenes.

~~~mermaid
flowchart LR
 V[Transformed primitive] --> B[Determine affected tiles]
 B --> L[Region / primitive lists]
 L --> P[Owned parameter storage]
 P --> I[ISP consumes tile data]
 I --> R[Retirement]
 R --> Q[Safe release]
~~~

This diagram illustrates responsibilities; it is not a binary layout or a universal tile-size assertion. General PowerVR architectural sources describe tile-based rendering, but a later core's tile dimensions must not be treated as SGX535 rev121 facts.

The Vitrail scene uses typed action/control, target, depth, shader and index/vertex records. The compact metadata serializer is documented under [binary metadata](binary-reference.md); the actual hardware stream is a separate grammar. At the boundary, a valid typed record is not proof the hardware knows what the bytes mean.

### Example: compact software metadata

| Section | Size/offset in the R140 serializer |
| --- | --- |
| Action record | 32 bytes at offset 0 |
| Control record | 80 bytes at offset 32 |
| USE header | 16 bytes at offset 112 |
| USE records | U x 24 bytes from offset 128 |
| Vertex/index window header | 16 bytes at offset 128 + 24U |
| Window records | W x 32 bytes from offset 144 + 24U |

Total metadata bytes = 144 + 24U + 32W. U and W are independently bounded by the admitted software schema. These are project metadata fields, not direct VDM, TA, ISP or PBE opcode encodings. Do not feed these bytes to the GPU or reinterpret route-specific pitch units without the paired kernel contract.

## 8. ISP: raster coverage, depth, stencil and visibility

The Image Synthesis Processor (ISP) determines candidate sample coverage and visibility according to state. Pixel centers and edge-inclusion rules determine the set of covered samples; adjacent primitives need consistent ownership of shared edges. Culling, clipping, scissor, sample count and depth/stencil semantics must be respected.

For a conceptual single-sample test of the RGB triangle, the signed edge function for directed A→B at sample P is:

~~~text
E(A,B,P) = (Bx-Ax)*(Py-Ay) - (By-Ay)*(Px-Ax)
~~~

Use consistent signed orientation and the API's shared-edge convention. For a sample strictly inside the reference triangle, e.g. P=(24.5,24.5), its barycentric weights are (0.46875, 0.265625, 0.265625). All vertex W values are 1, so the ideal RGB output is those weights. Conversion to RGBA8 can introduce rounding. Verify tolerance, channel order, exterior pixels and edge convention independently. This analytic example is not a measured SGX framebuffer image.

For different clip W values, an interpolated attribute a has the perspective-correct expression:

~~~text
a = sum(lambda_i * a_i / w_i) / sum(lambda_i / w_i)
~~~

Flat attributes use their defined provoking-vertex rule; they do not become smoothly interpolated simply because a vertex appears in two primitives.

### Depth and stencil

- Depth comparison takes incoming depth and the prior depth value under the configured function; LESS accepts 0.25 against stored 0.75, while GREATER would not.
- Depth write enable is distinct from depth testing. A passing fragment need not replace depth when writes are disabled.
- Stencil compare uses reference, mask and stored value; updates depend on stencil fail, depth fail or depth pass operations, and the stencil write mask.
- Packed formats require correct separation of depth and stencil bits. Writing only one aspect must preserve the other.
- Discard, alpha and shader depth modification can change the legal ordering of visibility tests and programmable shading.

The functional view does not assert undocumented hardware early/late sequencing. Test depth, stencil and coverage with separate exact controls, including unmodified regions. See [tile and engine operations](ops-tiles.md).

## 9. Fragment processing, texture fetch and blending

The fragment task receives interpolated or flat inputs. For a textured draw, the linked varyings and sampler state must match the native resource descriptor. The texture block translates supported coordinates into accesses, applies the admitted wrap/filter/mip behavior and makes the sampled values available for the shader. A view and a sampler are distinct objects; neither implies a validated GPU binding.

Start with constant color, then RGB interpolation, then one sampled texture with known texel pattern. Add nearest/linear selection, wrap modes, mip-level selection, combination with vertex color and multiple samplers separately. PVRTC payload size validation is not physical decompression proof. Vertex-stage sampling stays distinct from fragment-stage sampling.

Blending combines fragment output with prior target contents under configured RGB/alpha equations and factors. For simple source-alpha composition over opaque blue, a half-transparent red fragment gives approximately half red and half blue in linear channel arithmetic; the actual conversion, color space and alpha equation matter. Preserve target contents and draw order. A color mask controls the individual channels that can be modified.

A clear is not a blended draw: GL clear has its own mask, scissor and attachment rules. Test it separately. A shader-based texture copy and a dedicated 2D copy/fill are separate native pathways. See [texture operations](ops-texture.md) and [2D operations](ops-2d.md).

## 10. PBE and target storage

The pixel backend writes the admitted result to a color target with correct format, stride, extent, offset and address ownership. It must not corrupt adjacent allocations, row padding, unused channels or a disjoint depth/stencil attachment. Packing RGBA versus BGRA/XRGB is a semantic distinction; a correctly shaped pixel with the wrong order still fails.

A render pass has load/preserve/discard and store outcomes, with distinct writer tickets and content generations. The software render-pass state machine protects those transitions. Its simulated host completion receipt does not authenticate real hardware execution.

For a 64x64 RGBA8 tightly packed target, pitch is 256 bytes and logical storage is 16,384 bytes. Real allocations may include alignment/padding; the kernel must validate the actual byte extent and permissions.

## 11. Paired DRM admission and MMU

Native scene submission is mediated by a paired per-file context and binding registry. The logical flow is:

~~~mermaid
sequenceDiagram
 participant U as Vitrail userspace
 participant K as DRM parent
 participant G as SGX535
 U->>K: Typed scene + context + bindings
 K->>K: Version, owner, ranges, roles, grammar
 K->>K: Pin/map, acquire references, synchronize
 K->>G: Admit native work
 G-->>K: Stage and fault events
 K->>K: Associate actual retirement with job identity
 K-->>U: Exact result / retained error
 U->>U: Publish only completed visible generation
~~~

The historical UAPI exposes versioned context, render binding and scene request records; numerical ioctl offsets are not MMIO addresses. Read [DRM/UAPI](uapi.md). Kernel validation is independent of user-space admission. Preserve the existing owner, isolation, buffer references, MMU rights and validated register/state grammar. Do not use guessed register values or raw stream replay to bypass this boundary.

Public SGX event/status fields can identify TA-finished, pixel-end, DPM fault and BIF requester fault observations, among others; [Vitrail's decoder](https://github.com/reMESA-devgroup/vitrail/tree/vitrail-ng/vitrail-3D/beta-core/regs) explains their documented bit identities. A single event is not a per-job fence, and a simultaneous completion/fault combination must never be treated as proof the job succeeded.

## 12. Native retirement, visibility and presentation

~~~mermaid
stateDiagram-v2
 [*] --> Validated
 Validated --> Prepared
 Prepared --> Started
 Started --> Complete
 Complete --> Visible
 Visible --> Retired
 Retired --> Published
 Started --> Uncertain: error / timeout
 Uncertain --> Quarantined
 Quarantined --> Retired: independently verified recovery
~~~

This is a software receipt/lifetime model. Actual completion event and native retire stage must be validated per backend. A buffer must not be freed or recycled while the GPU or a consumer might access it. Error paths retain uncertain references. Retired target contents are not proof of a displayed window. With DRI3/Present, identify the X pixmap, DMA-BUF, target generation, acquire/idle fences, Present serial and actual consumer completion. A successful EGL pbuffer readback is separate from a complete desktop session. A native Wayland compositor needs matching GBM/KMS integration.

## 13. Qualified evidence and how to reproduce

| Experiment | What was demonstrated | What it does not prove |
| --- | --- | --- |
| FIRE #3 | Native triangle coverage and interpolated RGB on Mini 12 | Every, or arbitrary, shader/input combination |
| Scoped RGB + texture | Selected native sampling and color output cases | Complete texture format and wrap/LOD coverage |
| Selected depth/stencil and masks | Native scoped pixel/aspect preservation | Full depth/stencil conformance |
| Expanded points/lines | Native rasterization of generated triangle geometry | Hardware point and line grammar |
| WebGL local workload | 496 expected pixels in a physical SGX535 browser test | Complete WebGL conformance or all web apps |
| Official read_pixels case | Passed on specific revisions with native fills | The entire CTS or unrestricted desktop coexistence |

Qualification must verify actual GPU retirement and a meaningful target comparison, including alpha, coverage, depth/stencil and untouched guards. Keep exact revision, kernel, userspace, input state, hashes and result. Host/QEMU exercises encoders, bounds and ABI but cannot supply physical GPU execution. Use the actual official case names and independent PASS, FAIL, NOT_SUPPORTED and NOT_RUN results. No simulated image or generated reference should be mistaken for GPU evidence.

## 14. Debug the first failed boundary

| Symptom | Likely boundary to inspect first | Keep in mind |
| --- | --- | --- |
| Entire target unchanged | Admission, submission or store | Verify whether work was issued and retired; a successful API call may queue work |
| Triangle appears in wrong location | Vertex data, clip W, viewport | Compare non-inverted coordinate reference |
| Coverage correct, color wrong | USSE output linkage, interpolants, channel order | Vary only shader or output state |
| Texture solid/wrong | Binding, coordinates, format, descriptor, shader task | Test upload separately from native sampling |
| Depth wrong but color correct | Depth state and attachment lifetime | Compare depth bytes, preserve stencil |
| Correct readback but blank window | DRI3/Present or consumer ownership | Render completion is not presentation |
| EACCES | Object ownership or access-role validation | Fix contract, never simply remove the check |
| EBUSY | Owner or dependency collision | Do not free resources or bypass serialization |
| EIO or timeout | Fault/retirement boundary | Preserve resources, isolate and recover only with verified hardware quiescence |

## 15. Limits of the public native reference

The complete revision-specific USSE/PDS instruction and task grammar, VDM/TA/ISP/PBE bitfields and integrated kernel execution contracts remain source-review or specification tasks. No unknown opcodes, operand banks, numerical offsets, or purported silicon capabilities are filled by guesswork. Public Linux GMA500 supplies a useful set of named register fields; it does not define every native graphics command. Manufacturer explanations of tile-based rendering corroborate the functional decomposition, not the exact SGX535 word formats.

Primary references: [Khronos GLES2 specification](https://registry.khronos.org/OpenGL/specs/es/2.0/es_full_spec_2.0.pdf), [Mesa Gallium](https://docs.mesa3d.org/gallium/index.html), [Mesa NIR](https://docs.mesa3d.org/nir/index.html), [Linux DRM UAPI](https://docs.kernel.org/gpu/drm-uapi.html), [public GMA500 register definitions](https://github.com/torvalds/linux/blob/2c85ebc57b3e1817b6ce1a6b703928e113a90442/drivers/gpu/drm/gma500/psb_reg.h), and [PowerVR tile-based rendering architecture](https://blog.imaginationtech.com/a-look-at-the-powervr-graphics-architecture-tile-based-rendering/).

Further reading: [Anatomy of a polygon](polygon-walkthrough.md), [GPU experiments](gpu-experiments.md), [command catalog](command-catalog.md), [hardware atlas](atlas.md), and [build your own driver](ddk.md).
