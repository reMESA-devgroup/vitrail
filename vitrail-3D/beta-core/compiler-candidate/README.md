# Vitrail NIR candidate normalization — R237–R241 public subset

This MIT-licensed module extracts the shader normalization work developed for Vitrail R237–R241 into a standalone Mesa NIR helper. It uses the public NIR API, has no native GPU instruction encodings, no private runtime dependency, and performs no GPU access. The test builds a synthetic NIR vertex shader; it is not a driver test or a claim of OpenGL conformance.

## What it does

* Simplifies control flow, PHIs and duplicate expressions, then asks Mesa to unroll bounded loops according to the caller's compiler options (ordinary budget at most 16 iterations). It does not implement native branches.
* Re-promotes direct local accesses after unrolling and constant propagation expose array subscripts.
* Normalizes constant input/output slot offsets while preserving the semantic and physical Gallium slot mapping.
* Lowers a declared two-to-four-slot input array to direct typed loads and a balanced selection tree, with bounds checked before expansion. The slot limit is a **software bound supplied by the caller**; it is not a hardware capability. Unsupported runtime indexing or excessive PA/SA/temporary demand still requires rejection by the native backend.
* Uses Mesa's defined-lane and explicit SSA-undef normalization; it does not substitute defined values.

The caller must give the helper a private, lowered-IO shader candidate. A successful transformation means only that the IR changed; the caller must still validate and compile it, preserve the normal resource ownership and native command admission, and independently qualify execution. No native PDS, USSE, VDM or MMU packets are emitted here. The remaining native producer source is subject to separate provenance review.

## Reproduce offline using Mesa 25.2.0

Build the public Mesa source with NIR libraries enabled. A minimal native compiler-only build on Linux is:

```sh
meson setup build-nir /path/to/mesa-25.2.0 \
  --buildtype=release -Doptimization=2 \
  -Dgallium-drivers=[] -Dvulkan-drivers=[] -Dplatforms=[] \
  -Dopengl=false -Dglx=disabled -Degl=disabled -Dgbm=disabled \
  -Dgles1=disabled -Dgles2=disabled -Dllvm=disabled \
  -Dlibunwind=disabled -Dvalgrind=disabled -Dbuild-tests=false \
  -Dgallium-va=disabled -Dgallium-vdpau=disabled -Dvideo-codecs=[]
ninja -C build-nir src/compiler/nir/libnir.a src/compiler/libcompiler.a \
  src/util/libmesa_util.a src/util/libmesa_util_simd.a \
  src/c11/impl/libmesa_util_c11.a src/util/blake3/libblake3.a
python3 compile_with_mesa.py build-nir ./out
```

The compile helper uses only a trusted existing Mesa compilation database and generated headers, emitting two relocatable objects. Then, from the Mesa build directory (adapt the output path accordingly), link the structural host smoke test:

```sh
c++ -o /path/to/out/smoke_candidate \
  /path/to/out/smoke_candidate.o /path/to/out/vitrail_nir_candidate.o \
  -Wl,--start-group src/compiler/nir/libnir.a src/compiler/libcompiler.a \
  src/util/libmesa_util.a src/util/libmesa_util_simd.a \
  src/c11/impl/libmesa_util_c11.a src/util/blake3/libblake3.a \
  -Wl,--end-group -lz -lm -pthread -ldl
/path/to/out/smoke_candidate
```

Use the corresponding cross toolchain instead of the host C++ compiler for a cross build. The test does not load Mesa Gallium drivers or open device nodes.

## Verification and source identity

26 December 2026 UTC / 25 December BRT: original Vitrail source extracted and adapted from the R241 private normalization helpers, using the public Mesa 25.2.0 NIR interfaces. Both files and the smoke fixture compiled against Debian 12 i386 headers and linked into an ELF i386 executable. That executable was not run because the cloud kernel does not provide the required 32-bit execution environment. A separate native x86-64 NIR-only build passed both structural cases:

```text
limit=8 direct_mask=0xf unresolved=0
limit=2 direct_mask=0 unresolved=1
PASS: declared-slot expansion and bound refusal
```

The public subset does not claim the entirety of R241, which has paired sources retained privately while native contracts are reviewed. This AI-assisted source is intended for study and independent code review, not an automated upstream submission.

Public API reference: [Mesa NIR](https://docs.mesa3d.org/nir/index.html); [Mesa 25.2.0](https://gitlab.freedesktop.org/mesa/mesa/-/tree/mesa-25.2.0/src/compiler/nir). The existing project notices and provenance are unchanged.
