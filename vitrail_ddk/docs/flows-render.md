# Rendering: from API to pixel

## 1. Frame submission

```mermaid
flowchart TD
 App["OpenGL / GLES2 / WebGL workload"] --> Front["Mesa GLX / EGL / state tracker"]
 Front --> G["Gallium screen and context"]
 G --> Res["Bind resources and typed render state"]
 G --> Comp["NIR and native compiler"]
 Res --> Plan["Validated scene plan"]
 Comp --> Plan
 Plan --> U["DRM request: owner, role, extent"]
 U --> K{"Kernel checks pass?"}
 K -->|No| R["Reject before issue; keep state"]
 K -->|Yes| PDS["PDS dispatch and vertex transport"]
 PDS --> VS["USSE vertex execution"]
 VS --> TA["Tile / parameter work"]
 TA --> ISP["Raster and depth"]
 ISP --> FS["USSE fragment execution"]
 FS --> PBE["Pixel backend"]
 PBE --> BO["Retired color/depth backing"]
 BO --> O["Compare or publish"]
```

Physical output is qualified for specific fixtures, not every shader, state combination or stage encoding. The diagram is a software/hardware-oriented explanation, not a vendor register specification.

## 2. Compiler and resource linkage

```mermaid
flowchart LR
 NIR["NIR shader semantics"] --> IR["Typed IR / unsupported-op rejection"]
 IR --> S["Schedule and allocate temporaries"]
 S --> E["Native USSE encoding"]
 E --> L["Link VS outputs to FS inputs"]
 L --> PDS["Build PDS and input records"]
 PDS --> V["Independent packet / resource validator"]
 V -->|Accepted| Exec["Native scene"]
 V -->|Rejected| Err["Explicit error"]
 Exec --> Oracle["Physical pixel oracle and receipt"]
```

R134–R136 qualified bounded gradient, two-interpolant and square-root cases; R140 did not enlarge shader limits. Vertex texture fetch is still a roadmap target, not an advertised capacity.

## 3. Scissor without corrupting exterior pixels

```mermaid
sequenceDiagram
 participant API as GLES2
 participant BO as Original target
 participant C as GPU 2D engine
 participant S as Private scratch
 participant G as SGX535
 API->>C: Checked full pre-copy
 C->>S: Preserve original destination
 API->>G: Native draw at original viewport
 G->>S: Retired result
 S->>C: Resolve only clipped rectangle
 C->>BO: Publish inside rectangle
 Note over BO: Exterior unchanged
```

R131 failed the exterior oracle; the scratch-copy route introduced in R132/R133 was physically qualified for bounded cases. These are native GPU copies, not zero-copy.