# 01 — Resources, memory management and buffer lifetimes

The CPU and integrated graphics share platform memory, but a CPU pointer is not a GPU virtual address. A DRM GEM buffer object represents storage whose lifetime is controlled by references. GPU mappings and the display GTT are separate address-translation concerns. A handle is scoped to a DRM file; identical integers in different files need not identify the same BO. A resource description records format, dimensions, pitch, offset, storage size and intended access.

~~~mermaid
flowchart LR
 A[API resource] --> B[Checked layout]
 B --> C[GEM allocation]
 C --> D[File-owned handle]
 D --> E[Validated binding / range]
 E --> F[Pin and map]
 F --> G[GPU VA + access role]
 G --> H[Submit]
 H --> I[Retirement and visibility]
 I --> J[Publish or release]
~~~

## Software ownership

[resource.h](../include/remesa/resource.h) declares the portable resource object. [resource.c](../resource.c) implements initialization, mapping, begin, retire, publish, readable range, unmap and quarantine. Readable is stronger than allocated: the requested span must be within the BO, the writer must have completed and the correct content generation must be published. These are host-side transitions; they do not program actual page tables.

Use widened arithmetic to calculate the last byte of a linear 32-bit rectangle: the exclusive end is offset + (y + height - 1) * pitch + (x + width) * 4. Reject zero extents and overflow before multiplication. For mips, calculate each level independently from format block geometry. A view must not extend backing storage.

The real kernel backend must independently validate ownership, page range, rights, relocations and each buffer's role, obtaining references before submission. A userspace-supplied address or cookie is not proof of ownership. A timeout is not proof the GPU has stopped accessing storage.

~~~mermaid
stateDiagram-v2
 [*] --> Allocated
 Allocated --> Mapped
 Mapped --> WriterPending: begin
 WriterPending --> Retired: verified completion
 Retired --> Published: visibility established
 Published --> WriterPending: new operation
 Published --> Allocated: unmap
 WriterPending --> Quarantined: uncertain retirement
 Quarantined --> Retired: verified recovery
~~~

This is a high-level invariant; the exact portable model is defined by the C implementation. Before GPU reads publish CPU writes, hold mapping and page references, confirm the correct retirement event, establish coherence, publish the content generation, and release only after all producers and consumers have finished. DMA-BUF sharing does not eliminate this acquire/release contract.
