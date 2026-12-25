# Texture memory and sampling

## Texture addressing and sampling contracts

A mipmap is a set of separately defined levels, not just an alternate interpretation of the base image. For a 64 × 64 uncompressed RGBA8 level, tightly packed storage is 16,384 bytes. Repeatedly halving both dimensions until 1 × 1 yields seven levels: 64²+32²+16²+8²+4²+2²+1² = 5,461 texels or 21,844 bytes before padding. A target generator must retain the exact plane offsets, layout, alignment and allocated footprint for each level, instead of assuming the sum is the actual GPU texture-image size.

Normalized texture coordinates refer to sampling positions, not direct byte offsets. Wrap and filter state decide which texels contribute, and linear filtering may access multiple neighboring texels across a wrap boundary. Ordinary and projected coordinates need distinct handling; derivatives, explicit LOD and implicit mip selection require independently qualified shader semantics. Validate these state combinations against textures whose neighboring texels and mip levels have intentionally different colors. A uniform texture cannot reveal an incorrect LOD or coordinate-bank selection.

For compressed block formats the storage function depends on the format's block/minimum extent rules; the ordinary uncompressed width × height × bytes-per-pixel expression is not valid. PVRTC layout and partial updates are separate specification areas. Do not announce a compressed texture extension merely because a host parser accepts its payload; the decoder/sample path and actual filter behavior must succeed on the GPU. See [memory formats](memory-formats.md) and [USSE compiler](usse.md).

[Primary domain reference](https://registry.khronos.org/OpenGL/specs/es/2.0/es_full_spec_2.0.pdf) · [Domain implementation background](usse.md) · [Evidence and source methodology](operation-methodology.md) · [Interactive hardware atlas](assets/hardware/index.html)

<a id="op-texture-image"></a>
## Texture image allocation
**Operation ID:** `texture-image` · **Units:** API → MMU → TEX → USSE

The portable texture model admits a checked RGBA8/BGRA8 descriptor, owns ordinary backing, and keeps transfer lifetime separate from device sampling. Real texture creation additionally needs exact format, target, level and layout support.

**Published source:** [vitrail-3D/beta-core/vitrail_texture.h · remesa_texture_validate_desc](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_texture.h).

**Worked example:** A 64×32 tightly packed RGBA8 level needs 8,192 bytes. A physical layout with padding uses its actual checked pitch, not this nominal size.

**Verification strategy:** Run test_texture_contract.c for descriptor and lifetime errors, then separately validate GPU upload/sample with nonuniform channel data.

**Evidence scope:** Bounded physical BGRA and RGB formats.

**Related API entries:** `glCompressedTexImage1D`, `glCompressedTexImage2D`, `glCompressedTexImage3D`, `glCompressedTexSubImage1D`, `glCompressedTexSubImage2D`, `glCompressedTexSubImage3D`, `glTexImage1D`, `glTexImage2D`, `glTexImage3D`. See the [core API index](api-reference.md).

<a id="op-texture-update"></a>
## Subimage and partial update
**Operation ID:** `texture-update` · **Units:** API → MMU → 2D → TEX

A host upload validates rectangle, stride and capacity and must not overwrite a pending writer. New content invalidates any cached representation of the prior generation; the native transfer path needs a matching visibility contract.

**Published source:** [vitrail-3D/beta-core/vitrail_texture.h · remesa_texture_upload](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_texture.h).

**Worked example:** A 3×2 RGBA8 subimage with source row stride 16 needs bytes through 28 exclusive. At target (5,7), only six texels change; surrounding padding and texels are distinct.

**Verification strategy:** Test too-small source size, delayed writer and partial rectangle then read all bytes. Physical reuse/pressure must be observed on the paired actual texture path.

**Evidence scope:** Host/QEMU residency update; physical subset.

**Related API entries:** `glTexSubImage1D`, `glTexSubImage2D`, `glTexSubImage3D`. See the [core API index](api-reference.md).

<a id="op-texture-cube"></a>
## Cube maps
**Operation ID:** `texture-cube` · **Units:** TEX → USSE → PDS

The published atlas packs six faces in GL order into centered padded cells. It repeats edge texels and leaves unused cells deterministic; the actual face selection and projection must occur in the shader for native sampling.

**Published source:** [vitrail-3D/beta-core/vitrail_cube_atlas.h · remesa_cube_pack](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_cube_atlas.h).

**Worked example:** For N=64, atlas size is 8N×4N=512×256; BGRA storage is 524,288 bytes versus 98,304 bytes for six original faces. This is a software layout cost, not a hardware cube limit.

**Verification strategy:** Run test_r95_cube_atlas.c for all cells, edge replication and channel order; qualify six physical face directions and seams independently.

**Evidence scope:** Bounded lab work; complete physical conformance pending.

<a id="op-texture-filter"></a>
## Nearest and linear filtering
**Operation ID:** `texture-filter` · **Units:** TEX → USSE

The host reference demonstrates nearest sampling with bounded state; a native linear path needs independent source texel address, weighting and hardware sampler encoding. Filter and wrap are separate sampler states.

**Published source:** [vitrail-3D/beta-core/vitrail_texture.h · remesa_texture_sample_nearest](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_texture.h).

**Worked example:** A one-dimensional pair with colors 0 and 1 sampled halfway between their texel centers ideally yields 0.5 under linear filtering, whereas nearest selects one value.

**Verification strategy:** Use high-contrast neighboring texels, sample centers, half-texel positions and edges. Compare native R46-style nearest and linear outputs separately; host sampler is not a GPU fallback.

**Evidence scope:** Historical R46 physical examples.

**Related API entries:** `glGetTexParameterfv`, `glGetTexParameteriv`, `glTexParameterf`, `glTexParameterfv`, `glTexParameteri`, `glTexParameteriv`. See the [core API index](api-reference.md).

<a id="op-texture-wrap"></a>
## Wrap / clamp / repeat
**Operation ID:** `texture-wrap` · **Units:** TEX → USSE

Normalized coordinates outside [0,1] are interpreted by wrap policy. Clamp, repeat and mirrored repeat need distinct behavior, including interpolation across boundaries; the public software validator only admits its coded subset.

**Published source:** [vitrail-3D/beta-core/vitrail_sampler_state.h · remesa_sampler_state_validate](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_sampler_state.h).

**Worked example:** For repeat, s=-0.25 has fractional position 0.75; clamp-to-edge instead selects the near-edge texel. Sampling exact s=1 under repeat returns to the first period.

**Verification strategy:** Use different colors at both edges and negative/greater-than-one coordinates with both filter modes. A uniform image cannot reveal incorrect wrap behavior.

**Evidence scope:** Historical bounded REPEAT physical.

<a id="op-texture-mip"></a>
## Mipmaps and LOD
**Operation ID:** `texture-mip` · **Units:** TEX → USSE → MMU

Track dimensions, layout, offset and live level for every mip. An LOD selection is a shader/sampler contract; an allocation of all mip images proves no level fetch.

**Published source:** [vitrail-3D/beta-core/vitrail_texture_binding.h · remesa_texture_view_level_storage](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_texture_binding.h).

**Worked example:** For 64×32, levels until 1×1 contain 2048+512+128+32+8+2+1=2731 texels, 10,924 tightly packed RGBA8 bytes before alignment.

**Verification strategy:** Use distinct colors per mip and verify which level contributes for selected minification. Test missing levels, offset overflow and row padding.

**Evidence scope:** R40 mip chain physical subset.

**Related API entries:** `glGenerateMipmap`. See the [core API index](api-reference.md).

<a id="op-texture-npot"></a>
## NPOT texture rules
**Operation ID:** `texture-npot` · **Units:** API → TEX

Non-power-of-two dimensions affect level sizes and ES2 completeness rules. Allocation and filtering availability are separate; do not expose an extension on the basis of size acceptance.

**Architecture reference:** [memory-formats.md](memory-formats.md).

**Worked example:** A 3×5 RGBA8 image uses 60 logical bytes. Its mathematical mip chain 3×5, 1×2, 1×1 contains 18 texels, 72 bytes; completeness and filter/wrap rules still apply.

**Verification strategy:** Test 3×5 clamp+nearest first, then independently qualify repeat or mip filters according to API/extension requirements. Keep unsupported combinations explicit.

**Evidence scope:** API contract; broad support not qualified.

<a id="op-texture-pvrtc"></a>
## PVRTC compressed storage
**Operation ID:** `texture-pvrtc` · **Units:** API → TEX → MMU

The original host helper implements public PVRTC API storage-size/admission rules, including minimum compressed extents. It neither decompresses nor emits a native descriptor.

**Published source:** [vitrail-3D/experimental/pvrtc/pvrtc_api_payload.h · remesa_pvrtc_api_size](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/experimental/pvrtc/pvrtc_api_payload.h).

**Worked example:** For a 16×16 PVRTC v1 4-bpp image, nominal payload is 16×16×4/8=128 bytes; small dimensions must honor the format's minimum storage footprint.

**Verification strategy:** Run test_pvrtc_api_payload.c covering exact/short/full-update sizes and invalid dimensions. A physical sampling pattern is mandatory before declaring the extension enabled.

**Evidence scope:** Public API sizes tested host/QEMU; native decode unqualified.

<a id="op-texture-float"></a>
## Floating/half-float textures
**Operation ID:** `texture-float` · **Units:** TEX → USSE

Floating-point texture support is a compound feature: memory format, native sampling conversion, filtering and renderability may have different constraints. A half-float storage type is not evidence of floating-point arithmetic or linear filtering.

**Architecture reference:** [usse.md](usse.md).

**Worked example:** A 32×16 RGBA16F image has four 16-bit components per texel, total 4,096 logical bytes; RGBA32F doubles it.

**Verification strategy:** Test exact input bit patterns for ±0, finite values, conversion and nearest sampling, then separately qualify linear filtering and rendering. No native float-texture descriptor is established here.

**Evidence scope:** Unqualified.

<a id="op-texture-multi"></a>
## Multiple texture samplers
**Operation ID:** `texture-multi` · **Units:** PDS → USSE → TEX

Each bound view and sampler needs its own stage slot, immutable metadata and storage lifetime. A repeated texture sampled twice can share backing but not accidentally share a different sampler's state.

**Published source:** [vitrail-3D/beta-core/vitrail_sampler_state.h · remesa_sampler_fragment_metadata_snapshot](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_sampler_state.h).

**Worked example:** For colors (1,0.5,0) and (0.5,1,1), componentwise multiplication gives (0.5,0.5,0); swapping texture roles under a noncommutative subtraction would expose binding order.

**Verification strategy:** Use distinct texture state and UVs per slot, vary sampler count and check both accepted and rejected binding combinations. Historical multi-sampler scope is not the full advertised API matrix.

**Evidence scope:** Selected multi-sampler physical; comprehensive CTS pending.

**Related API entries:** `glActiveTexture`, `glClientActiveTexture`, `glMultiTexCoord1d`, `glMultiTexCoord1dv`, `glMultiTexCoord1f`, `glMultiTexCoord1fv`, `glMultiTexCoord1i`, `glMultiTexCoord1iv`, `glMultiTexCoord1s`, `glMultiTexCoord1sv`, `glMultiTexCoord2d`, `glMultiTexCoord2dv`, `glMultiTexCoord2f`, `glMultiTexCoord2fv`, `glMultiTexCoord2i`, `glMultiTexCoord2iv`, `glMultiTexCoord2s`, `glMultiTexCoord2sv`, `glMultiTexCoord3d`, `glMultiTexCoord3dv`, `glMultiTexCoord3f`, `glMultiTexCoord3fv`, `glMultiTexCoord3i`, `glMultiTexCoord3iv`, `glMultiTexCoord3s`, `glMultiTexCoord3sv`, `glMultiTexCoord4d`, `glMultiTexCoord4dv`, `glMultiTexCoord4f`, `glMultiTexCoord4fv`, `glMultiTexCoord4i`, `glMultiTexCoord4iv`, `glMultiTexCoord4s`, `glMultiTexCoord4sv`. See the [core API index](api-reference.md).

<a id="op-texture-vtf"></a>
## Vertex texture fetch
**Operation ID:** `texture-vtf` · **Units:** PDS → USSE → TEX

Vertex fetch from texture needs a stage-specific sampling opcode, linkage, storage and task resource contract distinct from fragment sampling. Current public materials do not establish the target's complete vertex-texture path.

**Architecture reference:** [native-encoders.md](native-encoders.md).

**Worked example:** A heightmap-driven vertex would consume a sampled scalar h at a vertex and emit position y+h; a fragment-only sample cannot change the triangle's geometry.

**Verification strategy:** Use geometry displacement and verify resulting silhouette before advertising vertex samplers; preserve the stage's zero-capability behavior until the paired route is proven.

**Evidence scope:** Not qualified; Part 2 target.

<a id="op-texture-copy"></a>
## CopyTexImage / framebuffer texture copy
**Operation ID:** `texture-copy` · **Units:** 2D → TEX → PBE → MMU

Plan checked source and destination subrectangles with format and byte extents. An arithmetic copy plan is not permission to issue a 3D or 2D transfer until alias, generation and lifetime are resolved.

**Published source:** [vitrail-3D/beta-core/vitrail_copytex_plan.h · vitrail_copytex_plan](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_copytex_plan.h).

**Worked example:** Copy a 16×8 RGBA8 region to offset (5,7); 128 pixels or 512 logical bytes are copied, but each source/destination row follows its own stride.

**Verification strategy:** Use distinct coordinate-coded pixels and nonzero offsets; test clipping, source/destination bounds, alias and untouched target exterior.

**Evidence scope:** Bounded physical copies.

**Related API entries:** `glCopyTexImage1D`, `glCopyTexImage2D`, `glCopyTexSubImage1D`, `glCopyTexSubImage2D`, `glCopyTexSubImage3D`. See the [core API index](api-reference.md).

<a id="op-texture-feedback"></a>
## Render-to-texture and feedback
**Operation ID:** `texture-feedback` · **Units:** PBE → TEX → FENCE → MMU

Sampling a previous render target requires its exact writer generation to retire and become visible. The texture model attaches a writer and waits through the caller's callback; terminal uncertainty quarantines the content.

**Published source:** [vitrail-3D/beta-core/vitrail_texture.h · remesa_texture_attach_writer](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/vitrail_texture.h).

**Worked example:** A writer at serial 41 remains attached if its wait reports EAGAIN; a success for the exact writer can clear the dependency, but a stale cached copy from generation 40 is still wrong.

**Verification strategy:** Exercise pending wait, terminal error and quarantine teardown in test_texture_contract.c; physically render a changing nonuniform image, then sample the updated generation.

**Evidence scope:** R140 physical render/sample/reuse.
