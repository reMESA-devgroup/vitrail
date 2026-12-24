# Validation and safe recovery

## 13. Evidence ladder

```mermaid
flowchart LR
 A["Licensed source / implementation"] --> B["Host: semantic and boundary tests"]
 B --> C["i386 / QEMU ABI"]
 C --> D["Physical native fixture"]
 D --> E["Independent pixel oracle"]
 E --> F["Visible window / consumer"]
 F --> G["Real workload and stability"]
```

R140: host policy 43 tests, matching kernel build CRCs, physical isolated EACCES regression and local WebGL control. VAIO P 6.1 remains compile-only. Do not skip evidence levels.

## 14. First failure and recovery

```mermaid
flowchart TD
 A["Operation returns error"] --> B{"Was hardware work issued?"}
 B -->|No| C["Record first refusal and exact parameters"]
 B -->|Yes / uncertain| D["Retain DMA-visible objects and stop"]
 C --> E["Reproduce with smaller deterministic fixture"]
 D --> F["Validated recovery / stock boot"]
 E --> G["Patch narrowly"]
 F --> G
 G --> H["Host and i386 regression"]
 H --> I["Physical fixture + prior control"]
 I --> J{"All intended checks pass?"}
 J -->|No| A
 J -->|Yes| K["Preserve full checkpoint and evidence"]
```

Never release uncertain hardware-accessible memory or increase a timeout merely to hide an error. The R140 first connection failure was inconclusive; the successful later boot was verified using the exact module BuildID.

## 15. Distribution compatibility and release

```mermaid
flowchart TD
 A["Target OS and exact kernel"] --> B["Build paired module with prepared headers"]
 B --> C{"ELF / vermagic / CRC match?"}
 C -->|No| X["Stop: incompatibility"]
 C -->|Yes| D["Verify Mesa / DDX loader dependencies"]
 D --> E{"Required libc and Xorg ABI available?"}
 E -->|No| X
 E -->|Yes| F["Preserve stock boot; isolated test candidate"]
 F --> G["Physical fixture and browser workload"]
 G --> H["Review scope, notices and source"]
 H --> I["Progressive release"]
```

The VAIO P candidate targeted 6.1.0-53-686-pae, with 304 matching symbol CRCs. The exact DDX tested on the Mini requires glibc 2.38 or later and video ABI 25.2; the target must validate this, not change its system libc just to load the DDX.