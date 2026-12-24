# Separate video and experimental paths

## 10. Video decode separation

```mermaid
flowchart LR
 A["H.264 stream"] --> V["VA-API / video backend"]
 V --> S{"Selected development track"}
 S --> L["Legacy MSVDX implementation"]
 S --> R["Independent public source reconstruction R17"]
 L --> F["Original firmware / MTX"]
 F --> N["NV12 output"]
 N --> O["Overlay2 / display"]
 R --> P["Public message envelope and validators"]
 P --> T["Queue callbacks / guarded MMIO object"]
 T -.->|Parent ownership, power and ABI not established| U["No physical decode claim"]
```

Historical legacy decode has physical evidence; the new public-source R17 is separately versioned. Its module self-test and transport build are not a qualified hardware decoder. No firmware-derived implementation is imported into the independent track.

## 11. Overlay lifetime

```mermaid
stateDiagram-v2
 [*] --> Decoded
 Decoded --> Ready: decode completion
 Ready --> Pending: present requested
 Pending --> Latched: display acknowledgement
 Latched --> Retained: display may still access surface
 Retained --> Reusable: retirement established
 Retained --> Held: retirement uncertain
 Reusable --> [*]
 Held --> Recovery: verified safe recovery
```

A latch event is not proof that the previous buffer is safe to release. Complete display retirement remains a separate qualification.

## 12. Experimental components

```mermaid
flowchart LR
 A["reMESA experimental architecture"] --> B["Vulkan ICD / native triangle work"]
 A --> C["PRISM-MTX heterogeneous compute"]
 B --> D["Per-operation native proof required"]
 C --> E["Software LZ4 validation"]
 E -.->|Not hardware-qualified| F["MTX execution / DMA proof"]
```

Do not present the experimental Vulkan route as full Vulkan support or the software LZ4 result as hardware offload.