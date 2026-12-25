# Texture memory and sampling

## Texture addressing and sampling contracts

A mipmap is a set of separately defined levels, not just an alternate interpretation of the base image. For a 64 × 64 uncompressed RGBA8 level, tightly packed storage is 16,384 bytes. Repeatedly halving both dimensions until 1 × 1 yields seven levels: 64²+32²+16²+8²+4²+2²+1² = 5,461 texels or 21,844 bytes before padding. A target generator must retain the exact plane offsets, layout, alignment and allocated footprint for each level, instead of assuming the sum is the actual GPU texture-image size.

Normalized texture coordinates refer to sampling positions, not direct byte offsets. Wrap and filter state decide which texels contribute, and linear filtering may access multiple neighboring texels across a wrap boundary. Ordinary and projected coordinates need distinct handling; derivatives, explicit LOD and implicit mip selection require independently qualified shader semantics. Validate these state combinations against textures whose neighboring texels and mip levels have intentionally different colors. A uniform texture cannot reveal an incorrect LOD or coordinate-bank selection.

For compressed block formats the storage function depends on the format's block/minimum extent rules; the ordinary uncompressed width × height × bytes-per-pixel expression is not valid. PVRTC layout and partial updates are separate specification areas. Do not announce a compressed texture extension merely because a host parser accepts its payload; the decoder/sample path and actual filter behavior must succeed on the GPU. See [memory formats](memory-formats.md) and [USSE compiler](usse.md).

[Source reference](https://registry.khronos.org/OpenGL/specs/es/2.0/es_full_spec_2.0.pdf) · [Implementation and evidence](usse.md) · [Interactive hardware atlas](assets/hardware/index.html)

These entries describe operation-level contracts. The API and general architecture are documented separately from the bounded Vitrail implementation and actual SGX535 evidence. Hardware register/command bits are included only when already independently established; a software state name is not itself a hardware register.

## Texture image allocation
**Operation ID:** `texture-image` · **Units:** API → MMU → TEX → USSE

Check target, format, type, level, row stride and dimensions; track layout and object generation. Separate storage from upload and sampler state.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** Bounded physical BGRA and RGB formats.

**Failure modes and oracle:** Wrong pitch, swizzle, upload beyond allocation. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glCompressedTexImage1D`, `glCompressedTexImage2D`, `glCompressedTexImage3D`, `glCompressedTexSubImage1D`, `glCompressedTexSubImage2D`, `glCompressedTexSubImage3D`, `glTexImage1D`, `glTexImage2D`, `glTexImage3D`. See [complete API index](api-reference.md).

## Subimage and partial update
**Operation ID:** `texture-update` · **Units:** API → MMU → 2D → TEX

Checked subrectangle and unpack alignment; preserve untouched texels and handle producer/consumer fences. No replacement of live backing.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** Host/QEMU residency update; physical subset.

**Failure modes and oracle:** Corrupt exterior, hidden reallocation, stale texture. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glTexSubImage1D`, `glTexSubImage2D`, `glTexSubImage3D`. See [complete API index](api-reference.md).

## Cube maps
**Operation ID:** `texture-cube` · **Units:** TEX → USSE → PDS

Validate six faces, level completeness, coordinate direction and native layout; face selection changes sampler addressing.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** Bounded lab work; complete physical conformance pending.

**Failure modes and oracle:** Wrong face orientation, seams, completeness. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Nearest and linear filtering
**Operation ID:** `texture-filter` · **Units:** TEX → USSE

Determine footprint, fractional weights and format conversion; use validated descriptor. Sample precision and coordinate semantics require numerical oracle.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** Historical R46 physical examples.

**Failure modes and oracle:** LOD or coordinate errors, incorrect bilinear weights. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glGetTexParameterfv`, `glGetTexParameteriv`, `glTexParameterf`, `glTexParameterfv`, `glTexParameteri`, `glTexParameteriv`. See [complete API index](api-reference.md).

## Wrap / clamp / repeat
**Operation ID:** `texture-wrap` · **Units:** TEX → USSE

Treat wrap modes independently per coordinate and account for NPOT restrictions; use exact edge and half-texel tests.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** Historical bounded REPEAT physical.

**Failure modes and oracle:** Wrap seam, border texel or NPOT alias. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Mipmaps and LOD
**Operation ID:** `texture-mip` · **Units:** TEX → USSE → MMU

Validate all level dimensions, offsets and completeness, choose LOD and filter according to shader/API. Base-only output does not prove mip support.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** R40 mip chain physical subset.

**Failure modes and oracle:** All samples level zero, invalid offsets, wrong LOD. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glGenerateMipmap`. See [complete API index](api-reference.md).

## NPOT texture rules
**Operation ID:** `texture-npot` · **Units:** API → TEX

GLES2 baseline NPOT completeness restricts mip and wrapping; extension cannot be advertised before complete semantics.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** API contract; broad support not qualified.

**Failure modes and oracle:** Unexpected incomplete texture, wrong fallback, wrap. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## PVRTC compressed storage
**Operation ID:** `texture-pvrtc` · **Units:** API → TEX → MMU

Validate supported compression variant, encoded block footprint and whole-level data. Avoid CPU decompress as proof of native sampling.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** Public API sizes tested host/QEMU; native decode unqualified.

**Failure modes and oracle:** Malformed upload, format/mip mismatch, extension falsely advertised. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Floating/half-float textures
**Operation ID:** `texture-float` · **Units:** TEX → USSE

Distinguish storage, filterability, renderability and precision. Every format combination needs its own qualification.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** Unqualified.

**Failure modes and oracle:** NaN/overflow, unsupported filtering, invalid render target. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## Multiple texture samplers
**Operation ID:** `texture-multi` · **Units:** PDS → USSE → TEX

Bind each resource distinct SA/data entry and read window; register pressure and sampler descriptor linkage limit admitted routes.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** Selected multi-sampler physical; comprehensive CTS pending.

**Failure modes and oracle:** Sampler alias, TEMP exhaustion, wrong secondary constants. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glActiveTexture`, `glClientActiveTexture`, `glMultiTexCoord1d`, `glMultiTexCoord1dv`, `glMultiTexCoord1f`, `glMultiTexCoord1fv`, `glMultiTexCoord1i`, `glMultiTexCoord1iv`, `glMultiTexCoord1s`, `glMultiTexCoord1sv`, `glMultiTexCoord2d`, `glMultiTexCoord2dv`, `glMultiTexCoord2f`, `glMultiTexCoord2fv`, `glMultiTexCoord2i`, `glMultiTexCoord2iv`, `glMultiTexCoord2s`, `glMultiTexCoord2sv`, `glMultiTexCoord3d`, `glMultiTexCoord3dv`, `glMultiTexCoord3f`, `glMultiTexCoord3fv`, `glMultiTexCoord3i`, `glMultiTexCoord3iv`, `glMultiTexCoord3s`, `glMultiTexCoord3sv`, `glMultiTexCoord4d`, `glMultiTexCoord4dv`, `glMultiTexCoord4f`, `glMultiTexCoord4fv`, `glMultiTexCoord4i`, `glMultiTexCoord4iv`, `glMultiTexCoord4s`, `glMultiTexCoord4sv`. See [complete API index](api-reference.md).

## Vertex texture fetch
**Operation ID:** `texture-vtf` · **Units:** PDS → USSE → TEX

Vertex sampling is a separate stage contract; GLSL syntax and fragment sampling do not prove vertex access.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** Not qualified; Part 2 target.

**Failure modes and oracle:** Wrong geometry, unavailable stage, false capability. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

## CopyTexImage / framebuffer texture copy
**Operation ID:** `texture-copy` · **Units:** 2D → TEX → PBE → MMU

Transfer only after source retirement, validate source and destination exact format/extent/orientation; distinguish copy from zero-copy alias.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** Bounded physical copies.

**Failure modes and oracle:** Self-overlap, wrong alpha, EACCES/stale lease. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glCopyTexImage1D`, `glCopyTexImage2D`, `glCopyTexSubImage1D`, `glCopyTexSubImage2D`, `glCopyTexSubImage3D`. See [complete API index](api-reference.md).

## Render-to-texture and feedback
**Operation ID:** `texture-feedback` · **Units:** PBE → TEX → FENCE → MMU

Retire producer before later texture sampling; avoid undefined feedback and preserve backing on role change.

**Implementation anchor:** Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.

**Evidence / limits:** R140 physical render/sample/reuse.

**Failure modes and oracle:** Access refusal, stale cached view, race. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.
