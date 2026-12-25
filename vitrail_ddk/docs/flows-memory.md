# Memory, ownership and R140

## 4. A buffer object lifecycle

```mermaid
stateDiagram-v2
 [*] --> Allocated
 Allocated --> Pinned
 Pinned --> Mapped
 Mapped --> Bound
 Bound --> Prepared
 Prepared --> Issued
 Issued --> Retired: hardware completion proven
 Issued --> Quarantined: uncertain completion
 Retired --> Bound: safe reuse
 Retired --> Released: all references ended
 Prepared --> Bound: reject before issue
 Quarantined --> Recovery: validated recovery only
 Released --> [*]
```

Kernel checks file ownership, ID and generation, extent, pages, mapping, leases and holds. The life of the CPU vmap is **not** the life of GPU pages or the GEM object.

## 5. R139 reproduction, R140 correction

```mermaid
flowchart TD
 A["Render target A"] --> B["Sample A in a distinct FBO"]
 B --> C["Retire native job"]
 C --> D{"Cached CPU vmap remains?"}
 D -->|No| N["Ordinary stage admission"]
 D -->|Yes| E{"Owner, leases, holds and jobs idle?"}
 E -->|No| F["Refuse; preserve references"]
 E -->|Yes| H["Retire only cached CPU vmap"]
 H --> I{"Original no-cached-view guard now true?"}
 I -->|No| F
 I -->|Yes| N
 N --> J["Typed 2D fill / copy"]
 J --> K["Reuse A, compare all pixels"]
```

Kernel receipt: `retired cached surface vmap reclaimed`. On R140 the same R139 fixture obtained 528,384 exact comparisons, three native scenes, four GPU 2D copies and zero CPU copies. No guard was bypassed and no pages, VA, extent or payload were changed by the mapping retirement.

## 6. Texture pressure policy

```mermaid
flowchart LR
 T["Texture resource"] --> A{"Ordinary staging budget available?"}
 A -->|Yes| N["Existing normal allocation"]
 A -->|No| B{"Qualified resident candidate?"}
 B -->|No| R["Return allocation error"]
 B -->|Yes| C["Resident backing with unchanged budget"]
 C --> D["Update and sample"]
 D --> E["Verify bytes and lifetime"]
```

R138's resident path passed host/i386 and a Gallium fixture. It was not exercised in the R140 local WebGL control; do not claim its physical behavior from other passing tests.

See [R139 source](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-3D/review/r139/README.md) and [R140 kernel source](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-krn/review/r140/README.md).