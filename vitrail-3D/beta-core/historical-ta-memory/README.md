# Historical TA parameter memory: public allocation and provider contract

A host-only checked reference for the GPLv2 historical Poulsbo kernel driver. The code reconstructs the **public software allocation interface**, not the internal DPM page layout or undocumented hardware commands. It cannot initialize hardware, generate the opaque provider cookie, clear hardware memory, or authorize its reuse.

## Allocation geometry

In the historical kernel, the TA memory info operation queries the external provider with a page count before allocating buffers. On success, the kernel requests two buffers of equal byte count: one hardware-data object and one parameter-memory object. The latter requests 1 MiB alignment. The two objects use distinct historical memory placement flags; their offsets are not a general physical address allocator.

For page count N and page size P, each allocation is N×P bytes. Therefore N=8192 and P=4096 yield:

| Object | Requested size |
|---|---:|
| Hardware-data allocation | 33,554,432 bytes (32 MiB) |
| Geometry parameter allocation | 33,554,432 bytes (32 MiB) |
| Total before other resources | 67,108,864 bytes (64 MiB) |

The reference validates nonzero counts, power-of-two page sizes compatible with 1 MiB alignment and overflow before narrowing. The binding check verifies alignment and that the two address ranges fit within a 32-bit offset representation. It does **not** prove buffer ownership or even that the buffers occupy different physical pages.

## Provider operation and DPM boundary

The historical TA memory cookie has 16 words (64 bytes). The public kernel receives it from its provider. The public source forwards the requested parameter and page-table offsets and the provider's cookie to the external TA-memory initialization/load operation; this does not describe the cookie's internal word semantics or the actual per-page DPM format.

After successful BO validation, the historical loop compares the parameter and table offsets before and after validation, and reloads when either changes or the force flag is set. It passes five declared flag bits (TA, raster, HOSTA, HOSTD, INIT), whose bitwise union is 0x1f. The helper reproduces only this **software trigger** for an already validated pair and can conservatively request reload when prior state is unknown. No claim of persistent buffer safety follows from equal offsets. The historical driver separately waits for scene data to be safe before clearing it, and marks the scene uncleared after the final pass. Neither this recipe nor equal offsets permits removing synchronization or skipping required initialization.

This explains the public separation between memory geometry, scene memory, provider-controlled hardware information and scheduling; it does not reveal where to write a raw DPM state word or how to build the native TA/ISP command stream. Those contracts still require independent evidence. The external proprietary provider was not examined or used here.

## Reproduce

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -fsanitize=undefined \
  vitrail_historical_ta.c test_historical_ta.c -o test-ta
./test-ta
```

Host x86-64 UBSan: 65,536 sizing cases, 16 reload combinations and additional overflow/alignment/altered-layout refusal cases passed. Debian 12 i386 compilation and link also succeeded; not executed. No physical device, driver or MMIO was accessed in these checks.

## Pinned source and license

Original checked implementation, GPL-2.0-only. Historical ABI facts from the openly licensed Linux kernel driver at commit 98b5307e5158a9ac401b29128ddd1184ae06b4d7. Historical code credits Intel Corporation (2007) and the register header credits Imagination Technologies Limited (2005–2007); the notices and GPLv2 licensing are preserved. See COPYING.

| Primary historical source | Git blob SHA-1 | Evidence |
| --- | --- | --- |
| [psb_scene.c 430–487](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_scene.c#L430-L487) | 84335fef02a8d6ecdde3c3bffbd436b48039e2b3 | Two buffer requests, sizing, parameter alignment |
| [psb_scene.c 217–282](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_scene.c#L217-L282) | 84335fef02a8d6ecdde3c3bffbd436b48039e2b3 | Validation, reload trigger, separate scene clearing |
| [psb_scene.h 72–82](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_scene.h#L72-L82) | e2c3d055a1442044d500849daea910ccd075d8c6 | TA memory structure |
| [psb_reg.h 544](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_reg.h#L544) | eb8a6169aeb712f69649cb485993e0efd736aaa8 | Opaque cookie size |
| [psb_drm.h 369–373](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_drm.h#L369-L373) | 3f0b52ea70a2cf1991980fe2e2adf62bea53e1f5 | Provider flag fields |
| [psb_xhw.c 268–334](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_xhw.c#L268-L334) | 6470ec0521b76b4d2bcfc548e1ec84f0c361d379 | Provider query/load and opaque cookie boundary |

The module does not emulate a provider, does not implement native DPM memory packets, and does not claim equivalence to every chipset or current Vitrail revision. Existing project notices are unchanged.
