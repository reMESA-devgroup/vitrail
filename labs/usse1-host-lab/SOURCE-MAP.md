# Source map

This standalone review artifact intentionally publishes only a bounded host subset. Original parent source revisions are immutable; this lab is not a release of either full source tree.

Parent references:
- R4 host research source checkpoint SHA256 1ee8d930cd4db3f297c3766f8705da413081f72c7ea085c64da191d1c01b2046.
- Independent R118 packing checkpoint SHA256 8f6722d2a5396f9818040f8b81105cb661f9b49706b813e0bf42e07df0d0e254.

R4 files: vitrail_research_target.c/.h (generic host experiment identifier renamed; behavior unchanged), vitrail_offline_symbolic.c/.h, vitrail_hre_index.h, tests/test_research_target.c. The api-fixture directory retains R4/R3 tester code with generic filenames and an explicit exact expected SGX renderer argument in place of a model-specific string check. Rendering logic and shader inputs are unchanged. The original checkpoint retains the platform-specific context and references. The LICENSE is the unchanged parent Mesa tree MIT license text.

Host-only slices of R4 source (one-based inclusive lines):
- vitrail_usse.h: 1..14,39..83, plus guard close. Native CPU codecs and declarations excluded.
- vitrail_pds.h: 1..9,12..76, plus guard close. Native/prefetch APIs excluded.
- vitrail_shader_ir.h: 1..91, plus guard close. NIR lowerer and physical encode declarations excluded.
- vitrail_usse.c: 1..2,5..301, with host_color.h declaration substituted for unused full-source includes. The exact function bodies contain only semantic validation, alias/value lowering and host serialization; hardware encoding is excluded.
- vitrail_pds.c: 1..2,7..212. Exact symbolic plan functions only, no native codecs or headers.
- vitrail_shader_ir.c: 1..2,4..427, with the host_color.h declaration replacing the full NIR header. Exact semantic functions.
- host_color.c: exact remesa_constant_rgba32 body from vitrail_nir.c with its MIT notice and standard includes. host_color.h contains only its declaration.

R118 standalone packing extract:
- vitrail_texture_state.c: exact span/overlap helpers, rectangular POT plan and Morton pack/compatibility functions. Removed the legacy native dimension_bits/dimension_mask fields from the standalone plan (and their recheck) to avoid exporting uncertain native metadata. All remaining validation and channel-order math kept. No native sampler/descriptor or TAG code included.
- vitrail_texture_state.h: plan, order and pack declarations, with dimension metadata removed; standard include guard and constants.
- vitrail_resource_layout.h: exact texture layout struct declarations only, independent standard includes.
- tests/test_public_bgra_mip_pack.c: verbatim R118 independent recursive test.
- The private R119 comment is not included.

Makefile and this README/source map are newly written review glue. The standalone candidate has no historical native source references, binary producer data, copied vendor code, hardware programs or binary artifacts. This is a scoped statement about the files included, not a retraction of any historical attribution in the private tree.
