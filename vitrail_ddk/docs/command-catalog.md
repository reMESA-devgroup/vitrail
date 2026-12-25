# Command catalog and evidence boundaries

This catalog maps the currently documented host-side commands and source families. It is not a complete disassembly of SGX or MTX, nor a complete register/ISA programming reference.

| Subsystem | What is documented | Where to read | Status |
|---|---|---|---|
| 3D | Typed scene request, action/control records, USE records, index/vertex windows | [Binary metadata](binary-reference.md), [DRM/UAPI](uapi.md) | Software grammar; hardware bits partial |
| USSE | Shader compiler, supported instruction/operand paths, semantic and register roles | [USSE](usse.md) | Subsets physically tested |
| PDS | Typed data and dispatch contracts | [PDS](pds.md) | Subsets physically tested |
| TA/ISP/PBE | Scene composition and pipeline transitions | [Tile pipeline](pipeline.md) | Hardware grammar partial |
| 2D | Typed copy and fill, bounds, pitch, mask, lifecycle and receipts | [Presentation](presentation.md), [DRM/UAPI](uapi.md) | Subsets physically tested; full semantics pending |
| MSVDX | Historical public host messages and validated structures | [Video transport](msvdx.md) | Independent physical decoder pending |
| Sync/recovery | File ownership, fence, publication, uncertain execution | [Errors](errors.md), [Validation](flows-validation.md) | Bounded tests only |

Each command needs an exact source revision, legal license/attribution, field units, accepted values, hardware revision, positive and negative test, and a physical receipt before a hardware-support claim. Unknown fields and unpublished proprietary-derived material stay absent from this catalog.