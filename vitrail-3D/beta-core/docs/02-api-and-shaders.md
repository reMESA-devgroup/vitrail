# 02 — API entry, vertex inputs and shader stages

## API to draw request

A GL application binds vertex arrays, index buffers, shaders, uniforms, textures, framebuffer and fixed-function state. Mesa lowers state through Gallium callbacks and NIR. The backend captures immutable draw state and admits only combinations it can implement completely.

[draw_packet.c](../draw_packet.c) checks a narrow diagnostic host packet with position/color and geometry bounds; it does not emit the VDM grammar. [vitrail_hre_index.h](../vitrail_hre_index.h) reads explicit-width indices, checks count and byte span, applies signed bias and yields an ordered index list and bounds. Its software limits are not silicon limits.

## Vertex stage

Calculate each active input span from stride, component type, offset, vertex rate and index range. The vertex program must produce clip XYZW and required varyings. Retain W: clipping and perspective division are different operations. PDS prepares task/input movement; USSE executes programmable instructions. Their exact task formats are revision-specific.

The [IR header](../vitrail_shader_ir.h) defines host scalar operations, types and stages, not SGX opcodes. The parent directory contains the previously published NIR lowering and IR validation. Resolve operations, input/output locations and uniforms before allocating hardware registers. Unsupported instructions must be refused, not encoded using guessed values.

## Fragment stage

Link inputs by location, width and interpolation mode. Perspective varyings depend on reciprocal W; flat varyings do not interpolate. First establish constant output, then RGB interpolation, then texturing. Validate a texture format, sampler, coordinate varying and mapped resource together. The [shader-storage implementation](../vitrail_shader_storage.c) provides immutable aligned host candidate bytes, metadata validation, reference replacement and bounded cookies. It cannot authenticate executable SGX bytes or upload them to the GPU.

## Implementation sequence

1. Lower the supported NIR operations into typed host IR.
2. Verify input definition, type, outputs and shader linkage.
3. Allocate native registers and stage-specific data.
4. Encode native USSE instructions using independently verified facts.
5. Link stage tasks and vertex/fragment data movement using the PDS grammar.
6. Check byte spans, code heap and alignment; hold owned objects.
7. Submit only through a validating paired kernel.

Steps 4–5 are not fulfilled by the public IR alone. The earlier public USE/PDS program-base codec describes register address arithmetic, not shader instructions or task controls.
