# Anatomy of a polygon: vertices to display

Consider three vertices carrying homogeneous position and color, an index triplet and an RGBA8 target. This API example is illustrative, not a capture of SGX commands.

```c
glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
glVertexAttribPointer(position, 4, GL_FLOAT, GL_FALSE, stride, offset);
glEnableVertexAttribArray(position);
glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer);
glUseProgram(program);
glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, 0);
```

1. The front end checks API arguments and captures current state.
2. Mesa's state tracker supplies Gallium resources, primitive mode, shaders, sampler/blend/depth state.
3. Native compiler links vertex exports to fragment inputs and encodes only supported operations.
4. Scene descriptor carries object mappings, layout, dimensions, pitch and roles; kernel independently validates ownership and ranges.
5. Vertex execution transforms positions, TA records tile membership, ISP evaluates coverage/depth and fragment execution colors visible samples.
6. Pixel backend stores the attachments. An exact retirement receipt authorizes sharing or transfer to a consumer. Actual presentation and consumer release remain distinct.

```mermaid
sequenceDiagram
 participant A as Application
 participant M as Mesa
 participant C as Compiler
 participant K as DRM
 participant G as SGX535
 participant D as Display
 A->>M: DrawElements + state + BOs
 M->>C: VS/FS IR and linkage
 C-->>M: Native shader and PDS plan
 M->>K: Scene + handles + ranges
 K->>K: owner, extents, dependencies, MMU
 K->>G: Accepted work
 G->>G: Vertex → TA → ISP → FS → PBE
 G-->>K: Completion / error
 K-->>M: Exact retirement receipt
 M->>D: Shared buffer + fence
 D-->>M: Consumer release
```

| Operation | Additional implementation questions |
| --- | --- |
| Triangle strip | Alternating winding, indexing, degenerate handling |
| Triangle fan | Shared first vertex, ordered assembly |
| Lines | Width, endpoints, clipping, interpolation |
| Points | Point size, coverage and point coordinate generation |
| Textures | UV linkage, wrap/filter, mip layout, lifetime |
| Transparency | Ordering, depth writes, blend factors, previous color |
| Stencil/depth | Comparison, mask, packed-channel preservation |
| FBO or shared drawable | Attachment ownership, orientation, export and fences |

Start with a known bounded triangle; change one variable, retain expected pixels and depth, confirm malformed input refuses before issue, compare the entire target including its exterior. Retirement with incorrect pixels remains a failure.

See [GPU experiments](gpu-experiments.md), [errors](errors.md) and [command catalog](command-catalog.md).
