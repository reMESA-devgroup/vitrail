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

## Work a triangle through the API equations

Use clip-space positions A=(-0.5,-0.5,0,1), B=(0.5,-0.5,0,1), C=(0,0.5,0,1). All satisfy the GLES clip inequalities -w ≤ x,y,z ≤ w for positive w. Do homogeneous clipping before dividing by w; dividing a vertex behind the eye first is not generally correct. In a 64 × 64 viewport with origin (0,0), perspective division and viewport transform map the three XY positions to (16,16), (48,16), and (32,48). Their signed projected double area is 1,024 square pixels; the geometric area is 512 square pixels. Raster coverage is a discrete result, not simply the area rounded to an integer. Pixel centers and ownership of samples on shared edges must follow the API rules.

The two-dimensional edge function for directed side AB is E_AB(P)=(B_x-A_x)(P_y-A_y)-(B_y-A_y)(P_x-A_x). For the CCW example, interior points have nonnegative values for all three sides before applying edge-boundary ownership. At P=(32.5,24.5), the weights obtained from the opposite edge functions divided by the signed double area are approximately (0.3515625, 0.3828125, 0.265625). The sum is exactly one. These numbers describe a mathematical raster oracle, not SGX535's internal fixed-point equation width.

A scalar attribute with vertex values a_i becomes:

`a(P) = (Σ λ_i a_i/w_i) / (Σ λ_i/w_i)`.

If every w is one, this is ordinary barycentric interpolation. If w differs, linear interpolation of the already-divided position weights alone is generally wrong. For vertex colors red, green and blue with constant w=1, the interior reference color is the three corresponding weights, with alpha one. For controlled validation choose a tolerance permitted by the actual target format and API precision; a matching flat-color image cannot establish this interpolation result.

The [GLES2 specification](https://registry.khronos.org/OpenGL/specs/es/2.0/es_full_spec_2.0.pdf) establishes the API semantics. It does not specify SGX instruction or state fields. The Vitrail native encoder has to honor the equations through its actual transformation, clipping, interpolation and store machinery.

## Vertex memory worked example

Assume the position is four FLOATs, followed by four FLOAT color components. A tightly packed record is 32 bytes, and three vertices occupy 96 bytes. The position attribute at offset zero needs bytes through offset 80 (vertex 2 base 64 plus 16); the color at offset 16 needs bytes through offset 96. A three-element GL_UNSIGNED_SHORT index sequence occupies 6 bytes. Every selected index must stay in the declared initialized vertex range. An allocation of 95 bytes fails the second attribute extent even though vertex position alone fits. This is why it is insufficient to validate only the first attribute, or only the nominal index buffer length.

The invocation captures attribute layout, referenced objects, linked shader, topology, viewport and target together. An asynchronous backend must not re-read mutable application-side pointers after validation. The public host `remesa_draw_packet` model instead limits input to already projected positions and one flat color, as described in [implementation lab](implementation-lab.md); it intentionally does not claim to implement this complete example.

## Read the image, not just the command return

Clear the target first to a distinctive background. Retain all color and depth bytes before issuing the draw. When the native work genuinely retires, compare interior colors with an independent oracle, check coverage around each edge separately and confirm that exterior background remains unchanged. Check the expected row orientation when using readback and display, because a correct rendering target can still be presented upside down. If the first native backend gate rejects the shader or clipped geometry, record the case as unsupported rather than substituting CPU rasterization.
