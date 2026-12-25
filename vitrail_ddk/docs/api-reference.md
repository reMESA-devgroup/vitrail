# Complete OpenGL 2.1 and GLES 2.0 core entry-point index

**551 desktop GL entries · 142 GLES 2.0 entries · 571 distinct names.** Generated directly from the Khronos GL registry XML bundled in the exact Mesa 25.2.0 release archive, SHA-256 verified against [Mesa release notes](https://docs.mesa3d.org/relnotes/25.2.0.html). The XML is the identifier and prototype source. This is an API requirement index, not a support matrix, hardware ISA or observed execution trace.

[Khronos API reference pages](https://registry.khronos.org/OpenGL-Refpages/) · [Interactive hardware atlas](assets/hardware/index.html)

| Name | Introduced / included | Semantic operation family |
| --- | --- | --- |
| `glAccum` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glActiveTexture` | GL 1.3, GLES 2.0 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glAlphaFunc` | GL 1.0 | [Discard and alpha test](ops-3d.md#op-alpha-test) |
| `glAreTexturesResident` | GL 1.1 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glArrayElement` | GL 1.1 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glAttachShader` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glBegin` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glBeginQuery` | GL 1.5 | [Occlusion and timing queries](ops-3d.md#op-queries) |
| `glBindAttribLocation` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glBindBuffer` | GL 1.5, GLES 2.0 | [Object names, lifecycle and state binding](ops-legacy.md#op-objects) |
| `glBindFramebuffer` | GLES 2.0 | [FBO, textures and renderbuffers](ops-3d.md#op-framebuffer) |
| `glBindRenderbuffer` | GLES 2.0 | [FBO, textures and renderbuffers](ops-3d.md#op-framebuffer) |
| `glBindTexture` | GL 1.1, GLES 2.0 | [Object names, lifecycle and state binding](ops-legacy.md#op-objects) |
| `glBitmap` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glBlendColor` | GL 1.4, GLES 2.0 | [Color and alpha blending](ops-3d.md#op-blending) |
| `glBlendEquation` | GL 1.4, GLES 2.0 | [Color and alpha blending](ops-3d.md#op-blending) |
| `glBlendEquationSeparate` | GL 2.0, GLES 2.0 | [Color and alpha blending](ops-3d.md#op-blending) |
| `glBlendFunc` | GL 1.0, GLES 2.0 | [Color and alpha blending](ops-3d.md#op-blending) |
| `glBlendFuncSeparate` | GL 1.4, GLES 2.0 | [Color and alpha blending](ops-3d.md#op-blending) |
| `glBufferData` | GL 1.5, GLES 2.0 | [Buffer-object allocation and ownership](ops-memory.md#op-bo) |
| `glBufferSubData` | GL 1.5, GLES 2.0 | [Buffer-object allocation and ownership](ops-memory.md#op-bo) |
| `glCallList` | GL 1.0 | [Display lists](ops-legacy.md#op-display-list) |
| `glCallLists` | GL 1.0 | [Display lists](ops-legacy.md#op-display-list) |
| `glCheckFramebufferStatus` | GLES 2.0 | [FBO, textures and renderbuffers](ops-3d.md#op-framebuffer) |
| `glClear` | GL 1.0, GLES 2.0 | [Color, depth and stencil clear](ops-3d.md#op-clear) |
| `glClearAccum` | GL 1.0 | [Color, depth and stencil clear](ops-3d.md#op-clear) |
| `glClearColor` | GL 1.0, GLES 2.0 | [Color, depth and stencil clear](ops-3d.md#op-clear) |
| `glClearDepth` | GL 1.0 | [Color, depth and stencil clear](ops-3d.md#op-clear) |
| `glClearDepthf` | GLES 2.0 | [Color, depth and stencil clear](ops-3d.md#op-clear) |
| `glClearIndex` | GL 1.0 | [Color, depth and stencil clear](ops-3d.md#op-clear) |
| `glClearStencil` | GL 1.0, GLES 2.0 | [Color, depth and stencil clear](ops-3d.md#op-clear) |
| `glClientActiveTexture` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glClipPlane` | GL 1.0 | [Homogeneous clipping](ops-3d.md#op-clipping) |
| `glColor3b` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3bv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3d` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3dv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3f` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3fv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3i` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3iv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3s` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3sv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3ub` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3ubv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3ui` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3uiv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3us` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor3usv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4b` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4bv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4d` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4dv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4f` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4fv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4i` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4iv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4s` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4sv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4ub` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4ubv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4ui` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4uiv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4us` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColor4usv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glColorMask` | GL 1.0, GLES 2.0 | [Per-channel color writes](ops-3d.md#op-color-mask) |
| `glColorMaterial` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glColorPointer` | GL 1.1 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glCompileShader` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glCompressedTexImage1D` | GL 1.3 | [Texture image allocation](ops-texture.md#op-texture-image) |
| `glCompressedTexImage2D` | GL 1.3, GLES 2.0 | [Texture image allocation](ops-texture.md#op-texture-image) |
| `glCompressedTexImage3D` | GL 1.3 | [Texture image allocation](ops-texture.md#op-texture-image) |
| `glCompressedTexSubImage1D` | GL 1.3 | [Texture image allocation](ops-texture.md#op-texture-image) |
| `glCompressedTexSubImage2D` | GL 1.3, GLES 2.0 | [Texture image allocation](ops-texture.md#op-texture-image) |
| `glCompressedTexSubImage3D` | GL 1.3 | [Texture image allocation](ops-texture.md#op-texture-image) |
| `glCopyPixels` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glCopyTexImage1D` | GL 1.1 | [CopyTexImage / framebuffer texture copy](ops-texture.md#op-texture-copy) |
| `glCopyTexImage2D` | GL 1.1, GLES 2.0 | [CopyTexImage / framebuffer texture copy](ops-texture.md#op-texture-copy) |
| `glCopyTexSubImage1D` | GL 1.1 | [CopyTexImage / framebuffer texture copy](ops-texture.md#op-texture-copy) |
| `glCopyTexSubImage2D` | GL 1.1, GLES 2.0 | [CopyTexImage / framebuffer texture copy](ops-texture.md#op-texture-copy) |
| `glCopyTexSubImage3D` | GL 1.2 | [CopyTexImage / framebuffer texture copy](ops-texture.md#op-texture-copy) |
| `glCreateProgram` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glCreateShader` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glCullFace` | GL 1.0, GLES 2.0 | [Face culling](ops-3d.md#op-culling) |
| `glDeleteBuffers` | GL 1.5, GLES 2.0 | [Object names, lifecycle and state binding](ops-legacy.md#op-objects) |
| `glDeleteFramebuffers` | GLES 2.0 | [FBO, textures and renderbuffers](ops-3d.md#op-framebuffer) |
| `glDeleteLists` | GL 1.0 | [Display lists](ops-legacy.md#op-display-list) |
| `glDeleteProgram` | GL 2.0, GLES 2.0 | [Object names, lifecycle and state binding](ops-legacy.md#op-objects) |
| `glDeleteQueries` | GL 1.5 | [Occlusion and timing queries](ops-3d.md#op-queries) |
| `glDeleteRenderbuffers` | GLES 2.0 | [FBO, textures and renderbuffers](ops-3d.md#op-framebuffer) |
| `glDeleteShader` | GL 2.0, GLES 2.0 | [Object names, lifecycle and state binding](ops-legacy.md#op-objects) |
| `glDeleteTextures` | GL 1.1, GLES 2.0 | [Object names, lifecycle and state binding](ops-legacy.md#op-objects) |
| `glDepthFunc` | GL 1.0, GLES 2.0 | [Depth test and writes](ops-3d.md#op-depth) |
| `glDepthMask` | GL 1.0, GLES 2.0 | [Depth test and writes](ops-3d.md#op-depth) |
| `glDepthRange` | GL 1.0 | [Depth range and polygon offset](ops-3d.md#op-depth-range) |
| `glDepthRangef` | GLES 2.0 | [Depth range and polygon offset](ops-3d.md#op-depth-range) |
| `glDetachShader` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glDisable` | GL 1.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glDisableClientState` | GL 1.1 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glDisableVertexAttribArray` | GL 2.0, GLES 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glDrawArrays` | GL 1.1, GLES 2.0 | [Primitive assembly](ops-3d.md#op-primitive-assembly) |
| `glDrawBuffer` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glDrawBuffers` | GL 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glDrawElements` | GL 1.1, GLES 2.0 | [Indexed draws](ops-3d.md#op-indexed) |
| `glDrawPixels` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glDrawRangeElements` | GL 1.2 | [Indexed draws](ops-3d.md#op-indexed) |
| `glEdgeFlag` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glEdgeFlagPointer` | GL 1.1 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glEdgeFlagv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glEnable` | GL 1.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glEnableClientState` | GL 1.1 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glEnableVertexAttribArray` | GL 2.0, GLES 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glEnd` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glEndList` | GL 1.0 | [Display lists](ops-legacy.md#op-display-list) |
| `glEndQuery` | GL 1.5 | [Occlusion and timing queries](ops-3d.md#op-queries) |
| `glEvalCoord1d` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glEvalCoord1dv` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glEvalCoord1f` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glEvalCoord1fv` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glEvalCoord2d` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glEvalCoord2dv` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glEvalCoord2f` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glEvalCoord2fv` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glEvalMesh1` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glEvalMesh2` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glEvalPoint1` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glEvalPoint2` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glFeedbackBuffer` | GL 1.0 | [Selection/feedback modes](ops-legacy.md#op-selection) |
| `glFinish` | GL 1.0, GLES 2.0 | [Flush and finish](ops-3d.md#op-flush) |
| `glFlush` | GL 1.0, GLES 2.0 | [Flush and finish](ops-3d.md#op-flush) |
| `glFogCoordPointer` | GL 1.4 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glFogCoordd` | GL 1.4 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glFogCoorddv` | GL 1.4 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glFogCoordf` | GL 1.4 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glFogCoordfv` | GL 1.4 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glFogf` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glFogfv` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glFogi` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glFogiv` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glFramebufferRenderbuffer` | GLES 2.0 | [FBO, textures and renderbuffers](ops-3d.md#op-framebuffer) |
| `glFramebufferTexture2D` | GLES 2.0 | [FBO, textures and renderbuffers](ops-3d.md#op-framebuffer) |
| `glFrontFace` | GL 1.0, GLES 2.0 | [Face culling](ops-3d.md#op-culling) |
| `glFrustum` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glGenBuffers` | GL 1.5, GLES 2.0 | [Object names, lifecycle and state binding](ops-legacy.md#op-objects) |
| `glGenFramebuffers` | GLES 2.0 | [FBO, textures and renderbuffers](ops-3d.md#op-framebuffer) |
| `glGenLists` | GL 1.0 | [Display lists](ops-legacy.md#op-display-list) |
| `glGenQueries` | GL 1.5 | [Occlusion and timing queries](ops-3d.md#op-queries) |
| `glGenRenderbuffers` | GLES 2.0 | [FBO, textures and renderbuffers](ops-3d.md#op-framebuffer) |
| `glGenTextures` | GL 1.1, GLES 2.0 | [Object names, lifecycle and state binding](ops-legacy.md#op-objects) |
| `glGenerateMipmap` | GLES 2.0 | [Mipmaps and LOD](ops-texture.md#op-texture-mip) |
| `glGetActiveAttrib` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glGetActiveUniform` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glGetAttachedShaders` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glGetAttribLocation` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glGetBooleanv` | GL 1.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetBufferParameteriv` | GL 1.5, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetBufferPointerv` | GL 1.5 | [Buffer-object allocation and ownership](ops-memory.md#op-bo) |
| `glGetBufferSubData` | GL 1.5 | [Buffer-object allocation and ownership](ops-memory.md#op-bo) |
| `glGetClipPlane` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetCompressedTexImage` | GL 1.3 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetDoublev` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetError` | GL 1.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetFloatv` | GL 1.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetFramebufferAttachmentParameteriv` | GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetIntegerv` | GL 1.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetLightfv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetLightiv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetMapdv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetMapfv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetMapiv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetMaterialfv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetMaterialiv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetPixelMapfv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetPixelMapuiv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetPixelMapusv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetPointerv` | GL 1.1 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetPolygonStipple` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetProgramInfoLog` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glGetProgramiv` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glGetQueryObjectiv` | GL 1.5 | [Occlusion and timing queries](ops-3d.md#op-queries) |
| `glGetQueryObjectuiv` | GL 1.5 | [Occlusion and timing queries](ops-3d.md#op-queries) |
| `glGetQueryiv` | GL 1.5 | [Occlusion and timing queries](ops-3d.md#op-queries) |
| `glGetRenderbufferParameteriv` | GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetShaderInfoLog` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glGetShaderPrecisionFormat` | GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glGetShaderSource` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glGetShaderiv` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glGetString` | GL 1.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetTexEnvfv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetTexEnviv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetTexGendv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetTexGenfv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetTexGeniv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetTexImage` | GL 1.0 | [Readback and pack layout](ops-3d.md#op-readpixels) |
| `glGetTexLevelParameterfv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetTexLevelParameteriv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetTexParameterfv` | GL 1.0, GLES 2.0 | [Nearest and linear filtering](ops-texture.md#op-texture-filter) |
| `glGetTexParameteriv` | GL 1.0, GLES 2.0 | [Nearest and linear filtering](ops-texture.md#op-texture-filter) |
| `glGetUniformLocation` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glGetUniformfv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glGetUniformiv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glGetVertexAttribPointerv` | GL 2.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetVertexAttribdv` | GL 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetVertexAttribfv` | GL 2.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glGetVertexAttribiv` | GL 2.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glHint` | GL 1.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glIndexMask` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glIndexPointer` | GL 1.1 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glIndexd` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glIndexdv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glIndexf` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glIndexfv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glIndexi` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glIndexiv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glIndexs` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glIndexsv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glIndexub` | GL 1.1 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glIndexubv` | GL 1.1 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glInitNames` | GL 1.0 | [Selection/feedback modes](ops-legacy.md#op-selection) |
| `glInterleavedArrays` | GL 1.1 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glIsBuffer` | GL 1.5, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glIsEnabled` | GL 1.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glIsFramebuffer` | GLES 2.0 | [FBO, textures and renderbuffers](ops-3d.md#op-framebuffer) |
| `glIsList` | GL 1.0 | [Display lists](ops-legacy.md#op-display-list) |
| `glIsProgram` | GL 2.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glIsQuery` | GL 1.5 | [Occlusion and timing queries](ops-3d.md#op-queries) |
| `glIsRenderbuffer` | GLES 2.0 | [FBO, textures and renderbuffers](ops-3d.md#op-framebuffer) |
| `glIsShader` | GL 2.0, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glIsTexture` | GL 1.1, GLES 2.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glLightModelf` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glLightModelfv` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glLightModeli` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glLightModeliv` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glLightf` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glLightfv` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glLighti` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glLightiv` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glLineStipple` | GL 1.0 | [Lines, strips and loops](ops-3d.md#op-lines) |
| `glLineWidth` | GL 1.0, GLES 2.0 | [Lines, strips and loops](ops-3d.md#op-lines) |
| `glLinkProgram` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glListBase` | GL 1.0 | [Display lists](ops-legacy.md#op-display-list) |
| `glLoadIdentity` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glLoadMatrixd` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glLoadMatrixf` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glLoadName` | GL 1.0 | [Selection/feedback modes](ops-legacy.md#op-selection) |
| `glLoadTransposeMatrixd` | GL 1.3 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glLoadTransposeMatrixf` | GL 1.3 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glLogicOp` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glMap1d` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glMap1f` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glMap2d` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glMap2f` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glMapBuffer` | GL 1.5 | [Buffer-object allocation and ownership](ops-memory.md#op-bo) |
| `glMapGrid1d` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glMapGrid1f` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glMapGrid2d` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glMapGrid2f` | GL 1.0 | [Evaluators and legacy geometry generation](ops-legacy.md#op-evaluator) |
| `glMaterialf` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glMaterialfv` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glMateriali` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glMaterialiv` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glMatrixMode` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glMultMatrixd` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glMultMatrixf` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glMultTransposeMatrixd` | GL 1.3 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glMultTransposeMatrixf` | GL 1.3 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glMultiDrawArrays` | GL 1.4 | [Primitive assembly](ops-3d.md#op-primitive-assembly) |
| `glMultiDrawElements` | GL 1.4 | [Indexed draws](ops-3d.md#op-indexed) |
| `glMultiTexCoord1d` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord1dv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord1f` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord1fv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord1i` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord1iv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord1s` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord1sv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord2d` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord2dv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord2f` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord2fv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord2i` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord2iv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord2s` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord2sv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord3d` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord3dv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord3f` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord3fv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord3i` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord3iv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord3s` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord3sv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord4d` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord4dv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord4f` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord4fv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord4i` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord4iv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord4s` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glMultiTexCoord4sv` | GL 1.3 | [Multiple texture samplers](ops-texture.md#op-texture-multi) |
| `glNewList` | GL 1.0 | [Display lists](ops-legacy.md#op-display-list) |
| `glNormal3b` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glNormal3bv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glNormal3d` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glNormal3dv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glNormal3f` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glNormal3fv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glNormal3i` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glNormal3iv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glNormal3s` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glNormal3sv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glNormalPointer` | GL 1.1 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glOrtho` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glPassThrough` | GL 1.0 | [Selection/feedback modes](ops-legacy.md#op-selection) |
| `glPixelMapfv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glPixelMapuiv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glPixelMapusv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glPixelStoref` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glPixelStorei` | GL 1.0, GLES 2.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glPixelTransferf` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glPixelTransferi` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glPixelZoom` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glPointParameterf` | GL 1.4 | [Points](ops-3d.md#op-points) |
| `glPointParameterfv` | GL 1.4 | [Points](ops-3d.md#op-points) |
| `glPointParameteri` | GL 1.4 | [Points](ops-3d.md#op-points) |
| `glPointParameteriv` | GL 1.4 | [Points](ops-3d.md#op-points) |
| `glPointSize` | GL 1.0 | [Points](ops-3d.md#op-points) |
| `glPolygonMode` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glPolygonOffset` | GL 1.1, GLES 2.0 | [Depth range and polygon offset](ops-3d.md#op-depth-range) |
| `glPolygonStipple` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glPopAttrib` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glPopClientAttrib` | GL 1.1 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glPopMatrix` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glPopName` | GL 1.0 | [Selection/feedback modes](ops-legacy.md#op-selection) |
| `glPrioritizeTextures` | GL 1.1 | [Object names, lifecycle and state binding](ops-legacy.md#op-objects) |
| `glPushAttrib` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glPushClientAttrib` | GL 1.1 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glPushMatrix` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glPushName` | GL 1.0 | [Selection/feedback modes](ops-legacy.md#op-selection) |
| `glRasterPos2d` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos2dv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos2f` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos2fv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos2i` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos2iv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos2s` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos2sv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos3d` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos3dv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos3f` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos3fv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos3i` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos3iv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos3s` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos3sv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos4d` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos4dv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos4f` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos4fv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos4i` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos4iv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos4s` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glRasterPos4sv` | GL 1.0 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glReadBuffer` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glReadPixels` | GL 1.0, GLES 2.0 | [Readback and pack layout](ops-3d.md#op-readpixels) |
| `glRectd` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glRectdv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glRectf` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glRectfv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glRecti` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glRectiv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glRects` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glRectsv` | GL 1.0 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glReleaseShaderCompiler` | GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glRenderMode` | GL 1.0 | [Selection/feedback modes](ops-legacy.md#op-selection) |
| `glRenderbufferStorage` | GLES 2.0 | [FBO, textures and renderbuffers](ops-3d.md#op-framebuffer) |
| `glRotated` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glRotatef` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glSampleCoverage` | GL 1.3, GLES 2.0 | [MSAA and coverage masks](ops-3d.md#op-multisample) |
| `glScaled` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glScalef` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glScissor` | GL 1.0, GLES 2.0 | [Scissor and empty rectangles](ops-3d.md#op-scissor) |
| `glSecondaryColor3b` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3bv` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3d` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3dv` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3f` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3fv` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3i` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3iv` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3s` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3sv` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3ub` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3ubv` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3ui` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3uiv` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3us` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColor3usv` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSecondaryColorPointer` | GL 1.4 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glSelectBuffer` | GL 1.0 | [Selection/feedback modes](ops-legacy.md#op-selection) |
| `glShadeModel` | GL 1.0 | [Fixed-function lighting and normals](ops-legacy.md#op-lighting) |
| `glShaderBinary` | GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glShaderSource` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glStencilFunc` | GL 1.0, GLES 2.0 | [Stencil compare, mask and operations](ops-3d.md#op-stencil) |
| `glStencilFuncSeparate` | GL 2.0, GLES 2.0 | [Stencil compare, mask and operations](ops-3d.md#op-stencil) |
| `glStencilMask` | GL 1.0, GLES 2.0 | [Stencil compare, mask and operations](ops-3d.md#op-stencil) |
| `glStencilMaskSeparate` | GL 2.0, GLES 2.0 | [Stencil compare, mask and operations](ops-3d.md#op-stencil) |
| `glStencilOp` | GL 1.0, GLES 2.0 | [Stencil compare, mask and operations](ops-3d.md#op-stencil) |
| `glStencilOpSeparate` | GL 2.0, GLES 2.0 | [Stencil compare, mask and operations](ops-3d.md#op-stencil) |
| `glTexCoord1d` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord1dv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord1f` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord1fv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord1i` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord1iv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord1s` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord1sv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord2d` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord2dv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord2f` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord2fv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord2i` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord2iv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord2s` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord2sv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord3d` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord3dv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord3f` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord3fv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord3i` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord3iv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord3s` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord3sv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord4d` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord4dv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord4f` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord4fv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord4i` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord4iv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord4s` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoord4sv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glTexCoordPointer` | GL 1.1 | [State and capability queries](ops-legacy.md#op-state-query) |
| `glTexEnvf` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glTexEnvfv` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glTexEnvi` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glTexEnviv` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glTexGend` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glTexGendv` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glTexGenf` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glTexGenfv` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glTexGeni` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glTexGeniv` | GL 1.0 | [Fog and texture combiners](ops-legacy.md#op-fog) |
| `glTexImage1D` | GL 1.0 | [Texture image allocation](ops-texture.md#op-texture-image) |
| `glTexImage2D` | GL 1.0, GLES 2.0 | [Texture image allocation](ops-texture.md#op-texture-image) |
| `glTexImage3D` | GL 1.2 | [Texture image allocation](ops-texture.md#op-texture-image) |
| `glTexParameterf` | GL 1.0, GLES 2.0 | [Nearest and linear filtering](ops-texture.md#op-texture-filter) |
| `glTexParameterfv` | GL 1.0, GLES 2.0 | [Nearest and linear filtering](ops-texture.md#op-texture-filter) |
| `glTexParameteri` | GL 1.0, GLES 2.0 | [Nearest and linear filtering](ops-texture.md#op-texture-filter) |
| `glTexParameteriv` | GL 1.0, GLES 2.0 | [Nearest and linear filtering](ops-texture.md#op-texture-filter) |
| `glTexSubImage1D` | GL 1.1 | [Subimage and partial update](ops-texture.md#op-texture-update) |
| `glTexSubImage2D` | GL 1.1, GLES 2.0 | [Subimage and partial update](ops-texture.md#op-texture-update) |
| `glTexSubImage3D` | GL 1.2 | [Subimage and partial update](ops-texture.md#op-texture-update) |
| `glTranslated` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glTranslatef` | GL 1.0 | [Matrix stacks and fixed transforms](ops-legacy.md#op-matrix-stack) |
| `glUniform1f` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform1fv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform1i` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform1iv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform2f` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform2fv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform2i` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform2iv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform3f` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform3fv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform3i` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform3iv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform4f` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform4fv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform4i` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniform4iv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniformMatrix2fv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniformMatrix2x3fv` | GL 2.1 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniformMatrix2x4fv` | GL 2.1 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniformMatrix3fv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniformMatrix3x2fv` | GL 2.1 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniformMatrix3x4fv` | GL 2.1 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniformMatrix4fv` | GL 2.0, GLES 2.0 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniformMatrix4x2fv` | GL 2.1 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUniformMatrix4x3fv` | GL 2.1 | [Uniforms and literal storage](ops-shader.md#op-uniforms) |
| `glUnmapBuffer` | GL 1.5 | [Buffer-object allocation and ownership](ops-memory.md#op-bo) |
| `glUseProgram` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glValidateProgram` | GL 2.0, GLES 2.0 | [GLSL → NIR → native compiler](ops-shader.md#op-nir-lowering) |
| `glVertex2d` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex2dv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex2f` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex2fv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex2i` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex2iv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex2s` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex2sv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex3d` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex3dv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex3f` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex3fv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex3i` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex3iv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex3s` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex3sv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex4d` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex4dv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex4f` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex4fv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex4i` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex4iv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex4s` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertex4sv` | GL 1.0 | [Immediate-mode glBegin/glEnd](ops-legacy.md#op-immediate) |
| `glVertexAttrib1d` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib1dv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib1f` | GL 2.0, GLES 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib1fv` | GL 2.0, GLES 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib1s` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib1sv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib2d` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib2dv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib2f` | GL 2.0, GLES 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib2fv` | GL 2.0, GLES 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib2s` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib2sv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib3d` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib3dv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib3f` | GL 2.0, GLES 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib3fv` | GL 2.0, GLES 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib3s` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib3sv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4Nbv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4Niv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4Nsv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4Nub` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4Nubv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4Nuiv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4Nusv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4bv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4d` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4dv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4f` | GL 2.0, GLES 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4fv` | GL 2.0, GLES 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4iv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4s` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4sv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4ubv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4uiv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttrib4usv` | GL 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexAttribPointer` | GL 2.0, GLES 2.0 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glVertexPointer` | GL 1.1 | [Vertex attributes and buffers](ops-3d.md#op-vertices) |
| `glViewport` | GL 1.0, GLES 2.0 | [Viewport and coordinate mapping](ops-3d.md#op-viewport) |
| `glWindowPos2d` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos2dv` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos2f` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos2fv` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos2i` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos2iv` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos2s` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos2sv` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos3d` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos3dv` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos3f` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos3fv` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos3i` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos3iv` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos3s` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
| `glWindowPos3sv` | GL 1.4 | [Pixel transfer and legacy draw/copy pixels](ops-legacy.md#op-pixel-transfer) |
