# MSVDX: independent video reconstruction

MSVDX is the dedicated video decode block, separate from SGX535 3D execution. The host constructs typed messages, bitstream and surface descriptors; the original MTX firmware remains a black box in the independent reconstruction. The 3D DDK does not imply video decoder compatibility.

| Area | Publicly documented contract / evidence |
|---|---|
| H.264 transport | Historical licensed PSB video sources describe message envelopes, slice parameters and DMA-related structures. |
| Queue and responses | Independent R12 work models the documented 32-byte render message and completion/failure/panic responses. The paired hardware variant still needs qualification. |
| LLDMA | The public descriptor header establishes a 32-byte descriptor, not every field's producer semantics. Missing fields remain unimplemented rather than inferred from firmware. |
| RENDEC and VLC | Public reference register/table definitions are separately traced and tested. |
| Kernel integration | Independent R14 self-test ran on the real Atom kernel with no video-block access. Later transport/MMIO objects are not physical decode qualification. |
| Original firmware | Needed for the current legacy video path; a redistribution license is being sought. No firmware images, decompiled routines or derived implementation from firmware are distributed here. |
| Overlay2 | Historical legacy 720p30 decode/display results near 29.86 fps; independent full video decoding and safe surface retirement remain distinct tasks. |

```mermaid
flowchart LR
 API["VA-API"] --> PP["H.264 parameters"]
 PP --> BUF["Bitstream + surface descriptors"]
 BUF --> ABI["Typed MSVDX ABI"]
 ABI --> MTX["Firmware black box"]
 MTX --> NV12["Decoded NV12"]
 NV12 --> O["Overlay2"]
 O --> R["Fence / retirement"]
```

The independent approach uses public licensed material with exact source provenance. The historical implementation and tests do not retroactively constitute a complete clean-room process. Keep the tracks isolated. The public [MSVDX provenance page](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/MSVDX-PROVENANCE.md) is the project's reference; do not treat it as a license to copy proprietary firmware.