# 05 — Synchronization, 2D coexistence and presentation

~~~mermaid
flowchart LR
 A[3D render] --> B[Native retirement]
 B --> C[Visibility and resource generation]
 C --> D{Consumer}
 D --> E[Readback / sampling]
 D --> F[DRI3 pixmap]
 F --> G[Present]
 D --> H[GBM / native Wayland]
 G --> I[Display scanout]
 H --> I
 I --> J[Release / idle]
~~~

A DMA-BUF identifies allocation storage, not proof its producer is finished. Export pitch, offset, format and dimensions with the handle, hold its references, and match the consumer's image layout. The producer must have retired and made the correct generation visible.

DRI3 buffer exchange and Present are distinct. Pixmap export can succeed while the compositor shows an earlier buffer. Track drawable, pixmap, shared BO, presentation serial/completion and consumer release. A pbuffer still requires a render target and correct ownership for readback. EGL/GLX/GBM loaders need a paired build. Native Wayland requires a demonstrated compositor and KMS/GBM presentation, not merely a compatible loader.

The dedicated [2D path](../../../vitrail-2d/beta-core/README.md) shares device ownership and memory constraints with the rest of the graphics stack. A desktop 2D operation must not monopolize or release unrelated 3D resources.

| Error | Inspect | Response |
| --- | --- | --- |
| EINVAL | Shape, bounds, ABI and reserved fields | Reject before issue |
| ENOTSUP | Unsupported operation, format, shader or mode | Refuse; do not fabricate support |
| EACCES | Ownership, rights or admission | Fix binding, never weaken protection |
| EBUSY | Pending writer, engine exclusion, consumer | Wait only on verified bounded dependency |
| ENOMEM | Allocation or budget | Free genuinely unused resources only |
| ETIMEDOUT / EIO | Missing completion, MMU or engine fault | Isolate and retain uncertain buffers pending recovery |

The historical experiments observed bounded 2D/3D coexistence failures. A successful ioctl is not a substitute for GPU retirement or visible presentation. Source availability does not establish fault-free desktop execution.
