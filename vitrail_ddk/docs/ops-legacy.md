# Legacy desktop OpenGL compatibility

## Translating older desktop OpenGL semantics

Legacy desktop GL includes fixed-function state and older vertex submission styles. A modern Gallium frontend can represent some fixed-function state using generated shaders, while texture environment, lighting, matrix and fog state still require the original API semantics. A native driver must not assume that support for programmable GLES2 means every generated desktop shader is immediately supported by its backend. Compile the actual generated IR and qualify the resulting primitive, interpolation and blend state.

Application startup and gameplay are different workloads. A menu may exercise repeated texture/filter and blending patterns while world rendering adds transforms, depth testing and large mesh updates. A simple window or triad of colored vertices entering the native path is useful evidence but cannot establish an entire game's compatibility or performance. Keep the actual application path, native submission and final visible output records distinct.

[Source reference](https://registry.khronos.org/OpenGL-Refpages/) · [Implementation and evidence](ddk.md) · [Interactive hardware atlas](assets/hardware/index.html)

These entries describe operation-level contracts. The API and general architecture are documented separately from the bounded Vitrail implementation and actual SGX535 evidence. Hardware register/command bits are included only when already independently established; a software state name is not itself a hardware register.

## Matrix stacks and fixed transforms
**Operation ID:** `matrix-stack` · **Units:** API → NIR → USSE

Maintain modelview/projection/texture stacks and matrix state. Mesa may translate fixed-function vertex behavior into shaders; this is architectural, not proof of all legacy variants.

**Implementation anchor:** Mesa compatibility state tracker and core GL frontend; conversion into programmable Gallium work is a general design route, not proof of exact Vitrail behavior.

**Evidence / limits:** Desktop GL 2.1 requirement; complete Vitrail GL compatibility unqualified.

**Failure modes and oracle:** Stack underflow/overflow, wrong matrix order. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glFrustum`, `glLoadIdentity`, `glLoadMatrixd`, `glLoadMatrixf`, `glMatrixMode`, `glMultMatrixd`, `glMultMatrixf`, `glOrtho`, `glPopMatrix`, `glPushMatrix`, `glRotated`, `glRotatef`, `glScaled`, `glScalef`, `glTranslated`, `glTranslatef`. See [complete API index](api-reference.md).

## Immediate-mode glBegin/glEnd
**Operation ID:** `immediate` · **Units:** API → VDM → USSE

Assemble per-vertex current attributes at each emitted vertex, enforce legal calls in Begin/End, batch to the equivalent topology; preserve ordering and current state.

**Implementation anchor:** Mesa compatibility state tracker and core GL frontend; conversion into programmable Gallium work is a general design route, not proof of exact Vitrail behavior.

**Evidence / limits:** API requirement; no complete legacy conformance.

**Failure modes and oracle:** Invalid operation, wrong attributes, incompatible topology. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glArrayElement`, `glBegin`, `glColor3b`, `glColor3bv`, `glColor3d`, `glColor3dv`, `glColor3f`, `glColor3fv`, `glColor3i`, `glColor3iv`, `glColor3s`, `glColor3sv`, `glColor3ub`, `glColor3ubv`, `glColor3ui`, `glColor3uiv`, `glColor3us`, `glColor3usv`, `glColor4b`, `glColor4bv`, `glColor4d`, `glColor4dv`, `glColor4f`, `glColor4fv`, `glColor4i`, `glColor4iv`, `glColor4s`, `glColor4sv`, `glColor4ub`, `glColor4ubv`, `glColor4ui`, `glColor4uiv`, `glColor4us`, `glColor4usv`, `glEdgeFlag`, `glEdgeFlagPointer`, `glEdgeFlagv`, `glEnd`, `glIndexd`, `glIndexdv`, `glIndexf`, `glIndexfv`, `glIndexs`, `glIndexsv`, `glNormal3b`, `glNormal3bv`, `glNormal3d`, `glNormal3dv`, `glNormal3f`, `glNormal3fv`, `glNormal3i`, `glNormal3iv`, `glNormal3s`, `glNormal3sv`, `glTexCoord1d`, `glTexCoord1dv`, `glTexCoord1f`, `glTexCoord1fv`, `glTexCoord1i`, `glTexCoord1iv`, `glTexCoord1s`, `glTexCoord1sv`, `glTexCoord2d`, `glTexCoord2dv`, `glTexCoord2f`, `glTexCoord2fv`, `glTexCoord2i`, `glTexCoord2iv`, `glTexCoord2s`, `glTexCoord2sv`, `glTexCoord3d`, `glTexCoord3dv`, `glTexCoord3f`, `glTexCoord3fv`, `glTexCoord3i`, `glTexCoord3iv`, `glTexCoord3s`, `glTexCoord3sv`, `glTexCoord4d`, `glTexCoord4dv`, `glTexCoord4f`, `glTexCoord4fv`, `glTexCoord4i`, `glTexCoord4iv`, `glTexCoord4s`, `glTexCoord4sv`, `glVertex2d`, `glVertex2dv`, `glVertex2f`, `glVertex2fv`, `glVertex2i`, `glVertex2iv`, `glVertex2s`, `glVertex2sv`, `glVertex3d`, `glVertex3dv`, `glVertex3f`, `glVertex3fv`, `glVertex3i`, `glVertex3iv`, `glVertex3s`, `glVertex3sv`, `glVertex4d`, `glVertex4dv`, `glVertex4f`, `glVertex4fv`, `glVertex4i`, `glVertex4iv`, `glVertex4s`, `glVertex4sv`. See [complete API index](api-reference.md).

## Fixed-function lighting and normals
**Operation ID:** `lighting` · **Units:** API → NIR → USSE

Evaluate light/material, transforms and normal normalization through compatible generated VS behavior. Fixed-function support is an API semantic obligation, not an SGX fixed-function unit claim.

**Implementation anchor:** Mesa compatibility state tracker and core GL frontend; conversion into programmable Gallium work is a general design route, not proof of exact Vitrail behavior.

**Evidence / limits:** Unqualified full compatibility.

**Failure modes and oracle:** Wrong spaces, two-sided lighting, unsupported modes. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glColorMaterial`, `glLightModelf`, `glLightModelfv`, `glLightModeli`, `glLightModeliv`, `glLightf`, `glLightfv`, `glLighti`, `glLightiv`, `glMaterialf`, `glMaterialfv`, `glMateriali`, `glMaterialiv`, `glNormalPointer`, `glShadeModel`. See [complete API index](api-reference.md).

## Fog and texture combiners
**Operation ID:** `fog` · **Units:** API → NIR → USSE → TEX

Translate fixed-function fog factor, texture environment combine and constants to equivalent fragment shader; preserve precision and ordering.

**Implementation anchor:** Mesa compatibility state tracker and core GL frontend; conversion into programmable Gallium work is a general design route, not proof of exact Vitrail behavior.

**Evidence / limits:** Desktop compatibility requirement, bounded 3D not full support.

**Failure modes and oracle:** Wrong blend, fog coordinate, combiner scale. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glFogCoordPointer`, `glFogCoordd`, `glFogCoorddv`, `glFogCoordf`, `glFogCoordfv`, `glFogf`, `glFogfv`, `glFogi`, `glFogiv`, `glTexEnvf`, `glTexEnvfv`, `glTexEnvi`, `glTexEnviv`, `glTexGend`, `glTexGendv`, `glTexGenf`, `glTexGenfv`, `glTexGeni`, `glTexGeniv`. See [complete API index](api-reference.md).

## Pixel transfer and legacy draw/copy pixels
**Operation ID:** `pixel-transfer` · **Units:** API → 2D → MMU → PBE

Honor pack/unpack, raster position, pixel transfer maps, alignment and clipping. A raw 2D copy does not automatically implement pixel-transfer semantics.

**Implementation anchor:** Mesa compatibility state tracker and core GL frontend; conversion into programmable Gallium work is a general design route, not proof of exact Vitrail behavior.

**Evidence / limits:** Unqualified full compatibility.

**Failure modes and oracle:** Wrong pixel zoom, conversion, readback. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glBitmap`, `glCopyPixels`, `glDrawPixels`, `glPixelMapfv`, `glPixelMapuiv`, `glPixelMapusv`, `glPixelStoref`, `glPixelStorei`, `glPixelTransferf`, `glPixelTransferi`, `glPixelZoom`, `glRasterPos2d`, `glRasterPos2dv`, `glRasterPos2f`, `glRasterPos2fv`, `glRasterPos2i`, `glRasterPos2iv`, `glRasterPos2s`, `glRasterPos2sv`, `glRasterPos3d`, `glRasterPos3dv`, `glRasterPos3f`, `glRasterPos3fv`, `glRasterPos3i`, `glRasterPos3iv`, `glRasterPos3s`, `glRasterPos3sv`, `glRasterPos4d`, `glRasterPos4dv`, `glRasterPos4f`, `glRasterPos4fv`, `glRasterPos4i`, `glRasterPos4iv`, `glRasterPos4s`, `glRasterPos4sv`, `glWindowPos2d`, `glWindowPos2dv`, `glWindowPos2f`, `glWindowPos2fv`, `glWindowPos2i`, `glWindowPos2iv`, `glWindowPos2s`, `glWindowPos2sv`, `glWindowPos3d`, `glWindowPos3dv`, `glWindowPos3f`, `glWindowPos3fv`, `glWindowPos3i`, `glWindowPos3iv`, `glWindowPos3s`, `glWindowPos3sv`. See [complete API index](api-reference.md).

## Display lists
**Operation ID:** `display-list` · **Units:** API → CPU → DRM

Capture legal commands/parameters, respect compile modes and execute ordering, object retention and nested calls; no claim GPU-resident list acceleration.

**Implementation anchor:** Mesa compatibility state tracker and core GL frontend; conversion into programmable Gallium work is a general design route, not proof of exact Vitrail behavior.

**Evidence / limits:** Unqualified full compatibility.

**Failure modes and oracle:** Stale state, illegal recursion, broken lifetime. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glCallList`, `glCallLists`, `glDeleteLists`, `glEndList`, `glGenLists`, `glIsList`, `glListBase`, `glNewList`. See [complete API index](api-reference.md).

## Evaluators and legacy geometry generation
**Operation ID:** `evaluator` · **Units:** API → CPU → VDM → TA

Generate API-defined polynomial coordinates and attributes before native geometry stage. Explicitly distinguish host semantic processing from CPU rasterization.

**Implementation anchor:** Mesa compatibility state tracker and core GL frontend; conversion into programmable Gallium work is a general design route, not proof of exact Vitrail behavior.

**Evidence / limits:** Unqualified compatibility.

**Failure modes and oracle:** Wrong control point/stride, grid evaluation. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glEvalCoord1d`, `glEvalCoord1dv`, `glEvalCoord1f`, `glEvalCoord1fv`, `glEvalCoord2d`, `glEvalCoord2dv`, `glEvalCoord2f`, `glEvalCoord2fv`, `glEvalMesh1`, `glEvalMesh2`, `glEvalPoint1`, `glEvalPoint2`, `glMap1d`, `glMap1f`, `glMap2d`, `glMap2f`, `glMapGrid1d`, `glMapGrid1f`, `glMapGrid2d`, `glMapGrid2f`. See [complete API index](api-reference.md).

## Selection/feedback modes
**Operation ID:** `selection` · **Units:** API → CPU → TA → ISP

Return API-defined hit/feedback records with proper name stack, buffer limits and viewport; ordinary rendered pixels do not prove selection mode.

**Implementation anchor:** Mesa compatibility state tracker and core GL frontend; conversion into programmable Gallium work is a general design route, not proof of exact Vitrail behavior.

**Evidence / limits:** Unqualified.

**Failure modes and oracle:** Overflow, wrong hits, missing tokens. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glFeedbackBuffer`, `glInitNames`, `glLoadName`, `glPassThrough`, `glPopName`, `glPushName`, `glRenderMode`, `glSelectBuffer`. See [complete API index](api-reference.md).

## State and capability queries
**Operation ID:** `state-query` · **Units:** API → DRM

Return actual context state and only qualified capabilities; API query can be host-side and is not evidence of a native GPU draw.

**Implementation anchor:** Mesa compatibility state tracker and core GL frontend; conversion into programmable Gallium work is a general design route, not proof of exact Vitrail behavior.

**Evidence / limits:** Observed scoped caps; no general conformance.

**Failure modes and oracle:** Inflated limits, incorrect enums, false vendor capability. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glAccum`, `glAreTexturesResident`, `glColorPointer`, `glDisable`, `glDrawBuffer`, `glDrawBuffers`, `glEnable`, `glGetBooleanv`, `glGetBufferParameteriv`, `glGetClipPlane`, `glGetCompressedTexImage`, `glGetDoublev`, `glGetError`, `glGetFloatv`, `glGetFramebufferAttachmentParameteriv`, `glGetIntegerv`, `glGetLightfv`, `glGetLightiv`, `glGetMapdv`, `glGetMapfv`, `glGetMapiv`, `glGetMaterialfv`, `glGetMaterialiv`, `glGetPixelMapfv`, `glGetPixelMapuiv`, `glGetPixelMapusv`, `glGetPointerv`, `glGetPolygonStipple`, `glGetRenderbufferParameteriv`, `glGetString`, `glGetTexEnvfv`, `glGetTexEnviv`, `glGetTexGendv`, `glGetTexGenfv`, `glGetTexGeniv`, `glGetTexLevelParameterfv`, `glGetTexLevelParameteriv`, `glGetVertexAttribPointerv`, `glGetVertexAttribdv`, `glGetVertexAttribfv`, `glGetVertexAttribiv`, `glHint`, `glIndexMask`, `glIndexPointer`, `glIndexi`, `glIndexiv`, `glIndexub`, `glIndexubv`, `glIsBuffer`, `glIsEnabled`, `glIsProgram`, `glIsShader`, `glIsTexture`, `glLoadTransposeMatrixd`, `glLoadTransposeMatrixf`, `glLogicOp`, `glMultTransposeMatrixd`, `glMultTransposeMatrixf`, `glPolygonMode`, `glPolygonStipple`, `glPopAttrib`, `glPopClientAttrib`, `glPushAttrib`, `glPushClientAttrib`, `glReadBuffer`, `glRectd`, `glRectdv`, `glRectf`, `glRectfv`, `glRecti`, `glRectiv`, `glRects`, `glRectsv`, `glSecondaryColor3b`, `glSecondaryColor3bv`, `glSecondaryColor3d`, `glSecondaryColor3dv`, `glSecondaryColor3f`, `glSecondaryColor3fv`, `glSecondaryColor3i`, `glSecondaryColor3iv`, `glSecondaryColor3s`, `glSecondaryColor3sv`, `glSecondaryColor3ub`, `glSecondaryColor3ubv`, `glSecondaryColor3ui`, `glSecondaryColor3uiv`, `glSecondaryColor3us`, `glSecondaryColor3usv`, `glSecondaryColorPointer`, `glTexCoordPointer`. See [complete API index](api-reference.md).

## Object names, lifecycle and state binding
**Operation ID:** `objects` · **Units:** API → MMU → DRM

Track object creation, bindings, refcounts, deletion and when in-flight storage remains live. Deleted GL name is not immediate memory release.

**Implementation anchor:** Mesa compatibility state tracker and core GL frontend; conversion into programmable Gallium work is a general design route, not proof of exact Vitrail behavior.

**Evidence / limits:** General API and typed resource contracts.

**Failure modes and oracle:** Use-after-free, wrong binding, stale name. Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.

**Related core API entries (semantic grouping, not observed call graph):** `glBindBuffer`, `glBindTexture`, `glDeleteBuffers`, `glDeleteProgram`, `glDeleteShader`, `glDeleteTextures`, `glGenBuffers`, `glGenTextures`, `glPrioritizeTextures`. See [complete API index](api-reference.md).
