# 2D-01 — How copies and fills work

The dedicated 2D block copies pixels or writes constant color into a linear surface, without a programmable 3D shader. The selected C implementation admits ARGB8888 linear surfaces. Actual execution requires an independently validating DRM backend.

~~~mermaid
flowchart LR
 R[Copy or fill] --> V[Validate surface and rectangle]
 V --> O[Authenticate BO and permissions]
 O --> G[GPU address window]
 G --> P[Typed packing]
 P --> Q[Serialized engine submit]
 Q --> F[Native completion]
 F --> C[Coherence and visibility]
 C --> U[Publish destination]
~~~

## Copy

1. Check object identity, 4-byte-aligned address and pitch.
2. Check rectangle bounds, source and destination byte spans.
3. For the same object, require identical layout. For distinct identities reject aliasing VA ranges.
4. Choose forward/reverse X and Y traversal according to source/destination origins so overlap does not destroy input pixels.
5. Pack source-copy ROP, surface records, coordinates and extent.
6. Kernel authenticates buffers, preserves references, serializes engine/request-window use and synchronizes writers.
7. Retire the actual native operation, make output visible and publish.

The function remesa_twod_copy_prepare performs the bounds checks and packing on trusted surface descriptions. It does not open or program the GPU. Address and ownership come from the validating kernel provider, not an arbitrary application pointer.

## Fill

remesa_twod_fill_prepare validates one destination. Its seven words encode the destination setup, constant-color field, origin, extent and flush; there is no source BO. The output plan still requires a validated backend and actual completion. The current narrow direct profile refuses width or height of eight. Other formats, rotation, masks and packed aspects need separate experiments and are not implemented in this subset.
