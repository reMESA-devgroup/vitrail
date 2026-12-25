# Vitrail engineering flows

<figure class="ddk-embed">
<iframe loading="lazy" title="Interactive state-machine inspector" src="assets/hardware/index.html#state"></iframe>
<figcaption>Interactive state-machine inspector · <a href="assets/hardware/index.html#state">Open standalone view</a></figcaption>
</figure>

This visual handbook complements the DDK and the [public architecture atlas](atlas.md): the Atlas maps source membership and literal references, while the flows here describe intended software control and data paths. An arrow is not proof that every hardware operation is qualified.

- [Architecture and rendering](flows-render.md)
- [Memory, ownership and R140 reuse](flows-memory.md)
- [Presentation, 2D and browser](flows-presentation.md)
- [Video, overlay and experimental components](flows-video.md)
- [Failure, recovery and release qualification](flows-validation.md)

```mermaid
flowchart LR
 A["Application / graphics API"] --> B["Vitrail userspace"]
 B --> C["Typed DRM UAPI"]
 C --> D["GMA500 kernel ownership"]
 D --> E["SGX535 3D"]
 E --> F["Retired surface"]
 F --> G["2D copy / presentation"]
 G --> H["Visible window"]
 C -.->|video interface separate| V["MSVDX track"]
 V -.->|independent reconstruction R17| W["Unqualified decode path"]
 C -.->|experimental| P["Prisma / Vulkan studies"]
```

**Evidence key:** solid arrows identify the described software path; dashed arrows indicate an independent or experimental path, not a completed integration. R140 passed a physical render-target reuse fixture and WebGL local control; complete application, API and other platform qualification remain open.