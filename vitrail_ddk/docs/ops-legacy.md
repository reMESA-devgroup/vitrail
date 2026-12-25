# Legacy desktop OpenGL compatibility

## Translating older desktop OpenGL semantics

Legacy desktop GL includes fixed-function state and older vertex submission styles. A modern Gallium frontend can represent some fixed-function state using generated shaders, while texture environment, lighting, matrix and fog state still require the original API semantics. A native driver must not assume that support for programmable GLES2 means every generated desktop shader is immediately supported by its backend. Compile the actual generated IR and qualify the resulting primitive, interpolation and blend state.

Application startup and gameplay are different workloads. A menu may exercise repeated texture/filter and blending patterns while world rendering adds transforms, depth testing and large mesh updates. A simple window or triad of colored vertices entering the native path is useful evidence but cannot establish an entire game's compatibility or performance. Keep the actual application path, native submission and final visible output records distinct.

[Primary domain reference](https://registry.khronos.org/OpenGL-Refpages/) · [Domain implementation background](ddk.md) · [Evidence and source methodology](operation-methodology.md) · [Interactive hardware atlas](assets/hardware/index.html)

<a id="op-matrix-stack"></a>
## Matrix stacks and fixed transforms
**Operation ID:** `matrix-stack` · **Units:** API → NIR → USSE

Legacy OpenGL matrix modes and push/pop state produce fixed-function transforms that a modern state tracker can lower to a programmable vertex stage. Multiplication order and distinct stacks must survive state capture.

**Architecture reference:** [ops-legacy.md](ops-legacy.md).

**Worked example:** For column-vector transform convention, translate x by 2 after scale x by 3 maps x=1 to 5; reversing operations yields 9.

**Verification strategy:** Use nested push/pop of different matrix modes and compare transformed geometry, then test stack overflow/underflow as API errors.

**Evidence scope:** Desktop GL 2.1 requirement; complete Vitrail GL compatibility unqualified.

**Related API entries:** `glFrustum`, `glLoadIdentity`, `glLoadMatrixd`, `glLoadMatrixf`, `glMatrixMode`, `glMultMatrixd`, `glMultMatrixf`, `glOrtho`, `glPopMatrix`, `glPushMatrix`, `glRotated`, `glRotatef`, `glScaled`, `glScalef`, `glTranslated`, `glTranslatef`. See the [core API index](api-reference.md).

<a id="op-immediate"></a>
## Immediate-mode glBegin/glEnd
**Operation ID:** `immediate` · **Units:** API → VDM → USSE

The current legacy vertex attributes are latched for each glVertex call inside a legal primitive submission. A frontend must batch the resulting ordered vertices through a checked native route without losing attribute changes.

**Architecture reference:** [ops-legacy.md](ops-legacy.md).

**Worked example:** Three calls with red, green and blue current color before each vertex should assemble one triangle with three distinct per-vertex colors.

**Verification strategy:** Test legal begin/end, attribute mutation between vertices, incomplete primitive and errors for illegal state change; compare interpolation rather than mere menu startup.

**Evidence scope:** API requirement; no complete legacy conformance.

**Related API entries:** `glArrayElement`, `glBegin`, `glColor3b`, `glColor3bv`, `glColor3d`, `glColor3dv`, `glColor3f`, `glColor3fv`, `glColor3i`, `glColor3iv`, `glColor3s`, `glColor3sv`, `glColor3ub`, `glColor3ubv`, `glColor3ui`, `glColor3uiv`, `glColor3us`, `glColor3usv`, `glColor4b`, `glColor4bv`, `glColor4d`, `glColor4dv`, `glColor4f`, `glColor4fv`, `glColor4i`, `glColor4iv`, `glColor4s`, `glColor4sv`, `glColor4ub`, `glColor4ubv`, `glColor4ui`, `glColor4uiv`, `glColor4us`, `glColor4usv`, `glEdgeFlag`, `glEdgeFlagPointer`, `glEdgeFlagv`, `glEnd`, `glIndexd`, `glIndexdv`, `glIndexf`, `glIndexfv`, `glIndexs`, `glIndexsv`, `glNormal3b`, `glNormal3bv`, `glNormal3d`, `glNormal3dv`, `glNormal3f`, `glNormal3fv`, `glNormal3i`, `glNormal3iv`, `glNormal3s`, `glNormal3sv`, `glTexCoord1d`, `glTexCoord1dv`, `glTexCoord1f`, `glTexCoord1fv`, `glTexCoord1i`, `glTexCoord1iv`, `glTexCoord1s`, `glTexCoord1sv`, `glTexCoord2d`, `glTexCoord2dv`, `glTexCoord2f`, `glTexCoord2fv`, `glTexCoord2i`, `glTexCoord2iv`, `glTexCoord2s`, `glTexCoord2sv`, `glTexCoord3d`, `glTexCoord3dv`, `glTexCoord3f`, `glTexCoord3fv`, `glTexCoord3i`, `glTexCoord3iv`, `glTexCoord3s`, `glTexCoord3sv`, `glTexCoord4d`, `glTexCoord4dv`, `glTexCoord4f`, `glTexCoord4fv`, `glTexCoord4i`, `glTexCoord4iv`, `glTexCoord4s`, `glTexCoord4sv`, `glVertex2d`, `glVertex2dv`, `glVertex2f`, `glVertex2fv`, `glVertex2i`, `glVertex2iv`, `glVertex2s`, `glVertex2sv`, `glVertex3d`, `glVertex3dv`, `glVertex3f`, `glVertex3fv`, `glVertex3i`, `glVertex3iv`, `glVertex3s`, `glVertex3sv`, `glVertex4d`, `glVertex4dv`, `glVertex4f`, `glVertex4fv`, `glVertex4i`, `glVertex4iv`, `glVertex4s`, `glVertex4sv`. See the [core API index](api-reference.md).

<a id="op-lighting"></a>
## Fixed-function lighting and normals
**Operation ID:** `lighting` · **Units:** API → NIR → USSE

The published classifier recognizes selected white-Lambert-style shader semantics, not all legacy lighting. Generated shader state needs transformed normals, material/light terms and correct attenuation/normalization where required.

**Published source:** [vitrail-3D/vitrail_shader_ir.h · remesa_shader_ir_white_lambert](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/vitrail_shader_ir.h).

**Worked example:** For unit normal n=(0,0,1) and light direction l=(0,0,1), diffuse max(dot(n,l),0)=1; l=(1,0,0) gives 0.

**Verification strategy:** Test orientation and nonuniform scaling of modelview normals with different materials/lights; qualify generated shader route and exact native output independently.

**Evidence scope:** Unqualified full compatibility.

**Related API entries:** `glColorMaterial`, `glLightModelf`, `glLightModelfv`, `glLightModeli`, `glLightModeliv`, `glLightf`, `glLightfv`, `glLighti`, `glLightiv`, `glMaterialf`, `glMaterialfv`, `glMateriali`, `glMaterialiv`, `glNormalPointer`, `glShadeModel`. See the [core API index](api-reference.md).

<a id="op-fog"></a>
## Fog and texture combiners
**Operation ID:** `fog` · **Units:** API → NIR → USSE → TEX

Fixed-function fog and texture combiners translate legacy state into fragment-semantic operations. Fog factor and texture environment order are distinct; a single color shader cannot establish complete compatibility.

**Architecture reference:** [ops-legacy.md](ops-legacy.md).

**Worked example:** For linear fog start=0,end=10,distance=2, ideal factor is 0.8; mixing red object with blue fog gives (0.8,0,0.2) before target conversion.

**Verification strategy:** Vary distance, modes and texture-combiner inputs with nonconstant colors; compare generated IR behavior and actual pixels, preserve alpha according to API.

**Evidence scope:** Desktop compatibility requirement, bounded 3D not full support.

**Related API entries:** `glFogCoordPointer`, `glFogCoordd`, `glFogCoorddv`, `glFogCoordf`, `glFogCoordfv`, `glFogf`, `glFogfv`, `glFogi`, `glFogiv`, `glTexEnvf`, `glTexEnvfv`, `glTexEnvi`, `glTexEnviv`, `glTexGend`, `glTexGendv`, `glTexGenf`, `glTexGenfv`, `glTexGeni`, `glTexGeniv`. See the [core API index](api-reference.md).

<a id="op-pixel-transfer"></a>
## Pixel transfer and legacy draw/copy pixels
**Operation ID:** `pixel-transfer` · **Units:** API → 2D → MMU → PBE

Legacy pixel transfer manipulates CPU-visible image data, pack/unpack layout, raster position and transforms; a native linear blit is only one possible backend. Format conversions and masks require independent semantics.

**Architecture reference:** [memory-formats.md](memory-formats.md).

**Worked example:** Five RGB8 pixels occupy 15 logical bytes; default alignment 4 may produce stride 16. Copying 16 as logical content would overwrite the next row's interpretation.

**Verification strategy:** Exercise odd widths, pixel-store settings and nonzero raster positions; check read/copy/draw paths separately with untouched padding sentinels.

**Evidence scope:** Unqualified full compatibility.

**Related API entries:** `glBitmap`, `glCopyPixels`, `glDrawPixels`, `glPixelMapfv`, `glPixelMapuiv`, `glPixelMapusv`, `glPixelStoref`, `glPixelStorei`, `glPixelTransferf`, `glPixelTransferi`, `glPixelZoom`, `glRasterPos2d`, `glRasterPos2dv`, `glRasterPos2f`, `glRasterPos2fv`, `glRasterPos2i`, `glRasterPos2iv`, `glRasterPos2s`, `glRasterPos2sv`, `glRasterPos3d`, `glRasterPos3dv`, `glRasterPos3f`, `glRasterPos3fv`, `glRasterPos3i`, `glRasterPos3iv`, `glRasterPos3s`, `glRasterPos3sv`, `glRasterPos4d`, `glRasterPos4dv`, `glRasterPos4f`, `glRasterPos4fv`, `glRasterPos4i`, `glRasterPos4iv`, `glRasterPos4s`, `glRasterPos4sv`, `glWindowPos2d`, `glWindowPos2dv`, `glWindowPos2f`, `glWindowPos2fv`, `glWindowPos2i`, `glWindowPos2iv`, `glWindowPos2s`, `glWindowPos2sv`, `glWindowPos3d`, `glWindowPos3dv`, `glWindowPos3f`, `glWindowPos3fv`, `glWindowPos3i`, `glWindowPos3iv`, `glWindowPos3s`, `glWindowPos3sv`. See the [core API index](api-reference.md).

<a id="op-display-list"></a>
## Display lists
**Operation ID:** `display-list` · **Units:** API → CPU → DRM

Display lists store compilable command sequences with API-defined recording/execution behavior. They are not SGX native command buffers and require correct replay of relevant state and object references.

**Architecture reference:** [ops-legacy.md](ops-legacy.md).

**Worked example:** A list that records two draws, executed twice, produces four semantic draw calls; actual batching may differ, but displayed result and state must match.

**Verification strategy:** Test COMPILE versus COMPILE_AND_EXECUTE, nested lists and state updates before replay, then compare actual native execution under supported operations.

**Evidence scope:** Unqualified full compatibility.

**Related API entries:** `glCallList`, `glCallLists`, `glDeleteLists`, `glEndList`, `glGenLists`, `glIsList`, `glListBase`, `glNewList`. See the [core API index](api-reference.md).

<a id="op-evaluator"></a>
## Evaluators and legacy geometry generation
**Operation ID:** `evaluator` · **Units:** API → CPU → VDM → TA

Evaluators generate geometry/attributes from parametric control data and basis functions. They require frontend computation and correct primitive assembly; a generic native triangle path does not qualify every evaluator mode.

**Architecture reference:** [ops-legacy.md](ops-legacy.md).

**Worked example:** A linear one-dimensional Bézier curve with P0=0,P1=8 evaluates at t=0.25 to (1-t)P0+tP1=2.

**Verification strategy:** Test endpoints, interior parameter values and grid orientation against independent analytic geometry, then compare native rasterization of the defined result.

**Evidence scope:** Unqualified compatibility.

**Related API entries:** `glEvalCoord1d`, `glEvalCoord1dv`, `glEvalCoord1f`, `glEvalCoord1fv`, `glEvalCoord2d`, `glEvalCoord2dv`, `glEvalCoord2f`, `glEvalCoord2fv`, `glEvalMesh1`, `glEvalMesh2`, `glEvalPoint1`, `glEvalPoint2`, `glMap1d`, `glMap1f`, `glMap2d`, `glMap2f`, `glMapGrid1d`, `glMapGrid1f`, `glMapGrid2d`, `glMapGrid2f`. See the [core API index](api-reference.md).

<a id="op-selection"></a>
## Selection/feedback modes
**Operation ID:** `selection` · **Units:** API → CPU → TA → ISP

Legacy selection/feedback records names or transformed primitive data into API-visible buffers rather than assuming normal color rendering. Buffer capacity, name stack and return status require exact API semantics.

**Architecture reference:** [ops-legacy.md](ops-legacy.md).

**Worked example:** A selection buffer of four 32-bit words holds 16 bytes; an output record whose required words exceed remaining capacity must not overrun it.

**Verification strategy:** Exercise isolated and multiple hits, zero hits, changing name stacks and undersized output buffers. No completed selection/feedback backend is claimed.

**Evidence scope:** Unqualified.

**Related API entries:** `glFeedbackBuffer`, `glInitNames`, `glLoadName`, `glPassThrough`, `glPopName`, `glPushName`, `glRenderMode`, `glSelectBuffer`. See the [core API index](api-reference.md).

<a id="op-state-query"></a>
## State and capability queries
**Operation ID:** `state-query` · **Units:** API → DRM

State queries report API-visible implementation values. Distinguish core-required minimum, current selected route, actual exposed context and theoretical hardware capability. Numeric values alone are not feature correctness.

**Architecture reference:** [conformance.md](conformance.md).

**Worked example:** For the historical WebGL scope the observed vertex attributes=9, FS uniforms=16 and vertex texture units=0; these recorded values do not establish a newer runtime or full API conformance.

**Verification strategy:** Query exact context/version/profile, compare limits to actual admitted operations and run representative boundary workloads; never inflate exposed caps ahead of evidence.

**Evidence scope:** Observed scoped caps; no general conformance.

**Related API entries:** `glAccum`, `glAreTexturesResident`, `glColorPointer`, `glDisable`, `glDrawBuffer`, `glDrawBuffers`, `glEnable`, `glGetBooleanv`, `glGetBufferParameteriv`, `glGetClipPlane`, `glGetCompressedTexImage`, `glGetDoublev`, `glGetError`, `glGetFloatv`, `glGetFramebufferAttachmentParameteriv`, `glGetIntegerv`, `glGetLightfv`, `glGetLightiv`, `glGetMapdv`, `glGetMapfv`, `glGetMapiv`, `glGetMaterialfv`, `glGetMaterialiv`, `glGetPixelMapfv`, `glGetPixelMapuiv`, `glGetPixelMapusv`, `glGetPointerv`, `glGetPolygonStipple`, `glGetRenderbufferParameteriv`, `glGetString`, `glGetTexEnvfv`, `glGetTexEnviv`, `glGetTexGendv`, `glGetTexGenfv`, `glGetTexGeniv`, `glGetTexLevelParameterfv`, `glGetTexLevelParameteriv`, `glGetVertexAttribPointerv`, `glGetVertexAttribdv`, `glGetVertexAttribfv`, `glGetVertexAttribiv`, `glHint`, `glIndexMask`, `glIndexPointer`, `glIndexi`, `glIndexiv`, `glIndexub`, `glIndexubv`, `glIsBuffer`, `glIsEnabled`, `glIsProgram`, `glIsShader`, `glIsTexture`, `glLoadTransposeMatrixd`, `glLoadTransposeMatrixf`, `glLogicOp`, `glMultTransposeMatrixd`, `glMultTransposeMatrixf`, `glPolygonMode`, `glPolygonStipple`, `glPopAttrib`, `glPopClientAttrib`, `glPushAttrib`, `glPushClientAttrib`, `glReadBuffer`, `glRectd`, `glRectdv`, `glRectf`, `glRectfv`, `glRecti`, `glRectiv`, `glRects`, `glRectsv`, `glSecondaryColor3b`, `glSecondaryColor3bv`, `glSecondaryColor3d`, `glSecondaryColor3dv`, `glSecondaryColor3f`, `glSecondaryColor3fv`, `glSecondaryColor3i`, `glSecondaryColor3iv`, `glSecondaryColor3s`, `glSecondaryColor3sv`, `glSecondaryColor3ub`, `glSecondaryColor3ubv`, `glSecondaryColor3ui`, `glSecondaryColor3uiv`, `glSecondaryColor3us`, `glSecondaryColor3usv`, `glSecondaryColorPointer`, `glTexCoordPointer`. See the [core API index](api-reference.md).

<a id="op-objects"></a>
## Object names, lifecycle and state binding
**Operation ID:** `objects` · **Units:** API → MMU → DRM

API object names, bindings and actual reference lifetime differ. Deleting an application name does not allow freeing backing still retained by a submitted operation. File-scoped context and resource model validate live ownership.

**Published source:** [vitrail-3D/beta-core/include/remesa/resource.h · remesa_resource_unmap](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/beta-core/include/remesa/resource.h).

**Worked example:** Deleting texture name 5 while a draw retains its backing must not free that backing; a newly assigned name 5 may refer to a different generation.

**Verification strategy:** Test create/bind/delete/reuse with delayed writer and consumer retirement; published host resource lifecycle refusal is separate from complete core GL object semantics.

**Evidence scope:** General API and typed resource contracts.

**Related API entries:** `glBindBuffer`, `glBindTexture`, `glDeleteBuffers`, `glDeleteProgram`, `glDeleteShader`, `glDeleteTextures`, `glGenBuffers`, `glGenTextures`, `glPrioritizeTextures`. See the [core API index](api-reference.md).
