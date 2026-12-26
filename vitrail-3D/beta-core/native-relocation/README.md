# Historical Poulsbo PDS and USE relocation arithmetic

This standalone GPL-2.0-only reference implements checked address and field arithmetic documented in the public historical Poulsbo kernel driver. It is an executable **native shader relocation building block**, not a complete USSE/PDS assembler, opcode grammar, current Vitrail UAPI, or hardware initialization routine. Its inputs are abstract, already validated buffer ranges. It never opens DRM devices, accesses MMIO, allocates GPU memory, or chooses a hardware bank.

## 1. PDS-relative address

The historical kernel locates PDS allocations in the interval [0x20000000, 0x40000000). For a buffer mapped at GPU address A, an in-buffer byte offset d and an extent n, the relative value is:

    addr = A + d
    relative = addr - 0x20000000

For example, A=0x20000000 and d=0x100 give relative=0x100. An address below the interval or at its exclusive upper endpoint is refused. The wrapper additionally verifies that the complete requested extent lies in the buffer and PDS interval; it handles arithmetic in 64 bits before narrowing to 32 bits. The historical mapping is not a universal GPU virtual-address allocation policy.

## 2. USE window

The historical USE base-register manager uses a 0x80000-byte window with an offset mask of 0x7ffff. A candidate base is the address rounded down to that boundary; relative code offset is addr−base. The historical reuse predicate requires the requested end to be strictly below base+window size. For example, 0x20001280 gives base=0x20000000, relative=0x1280. The pure function refuses a code extent that crosses or exactly touches the upper bound.

The historical kernel only allows vertex and pixel data masters for shader relocation. The wrapper enforces that too. It does not actually select the bank or claim a fence has retired. The caller needs the bank manager, MMU ownership and hardware lifetime checks. The separate public [program register codec](../../public-mmio/vitrail_public_program_regs.h) handles verified base-register fields; it is not an instruction encoder either.

## 3. Masked word

Historical shift fields are two unsigned 16-bit values in one 32-bit descriptor: the low half is left shift, the high half is alignment/right shift. The historical operation is a right shift followed by a left shift, then merge into the selected destination mask against the background. Example:

    value = 0x100
    right = 7, left = 4
    shifted = (0x100 >> 7) << 4 = 0x20
    mask = 0xF0, background = 0xA5A5A5A5
    word = 0xA5A5A525

This reference deliberately rejects shift counts over 31, nonaligned inputs, overflow, empty masks, and nonzero bits lost outside the selected mask. The original historical operation could truncate bits by masking; this stricter behavior is not a drop-in replacement for all historical callers. On failure all public output parameters remain unchanged. The actual command field's required alignment and mask are still the responsibility of the verified command specification; no guessed opcode or task descriptor is supplied.

## 4. Reproduce

```sh
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
  -fsanitize=undefined vitrail_historical_reloc.c test_historical_reloc.c -o test-reloc
./test-reloc
```

Verified 25 December 2026 BRT: x86-64 host, UBSan, 131,072 PDS page-address cases, 131,072 USE window cases, 65,536 field insertion cases, boundary and refusal checks passing. Also built and linked for Debian 12 i386; that binary was not executed. No driver or physical GPU accessed in these tests. No acceleration, full native ISA or conformance is asserted.

## Source and license

Original Vitrail checked implementation, GPL-2.0-only, with historical ABI facts from the following **pinned GPLv2 source**. Historical code carries Intel Corporation (2007) copyright; psb_reg.h also carries Imagination Technologies Limited (2005–2007) copyright. Source notices are retained through attribution here and in the headers; COPYING contains GPLv2. This module does not use firmware, undocumented external instructions, or restricted material. It does not alter the existing Vitrail project notices.

| Public source (commit 98b5307e5158a9ac401b29128ddd1184ae06b4d7) | Git blob SHA-1 | Relevant scope |
| --- | --- | --- |
| [psb_drv.h lines 98–99](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_drv.h#L98-L99) | 4a0af8cef0ca9943bce611c553529a8003efb1bb | PDS interval |
| [psb_sgx.c lines 689–770](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_sgx.c#L689-L770) | 30271137ea1bdf5c69b957ef9173fc79d522d320 | PDS-relative relocation, data-master restriction and word arithmetic |
| [psb_drm.h lines 120–136](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_drm.h#L120-L136) | 3f0b52ea70a2cf1991980fe2e2adf62bea53e1f5 | Packed shift fields |
| [psb_reg.h lines 103–104](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_reg.h#L103-L104) | eb8a6169aeb712f69649cb485993e0efd736aaa8 | USE window size |
| [psb_regman.c lines 42–118](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_regman.c#L42-L118) | 5b9be869399db55e38093ac6331b13e1fa011d3e | Candidate base and strict range predicate |

The historical ABI was independently documented by its publicly licensed kernel source. The checked redesign above is not a substitute for a current secure kernel validator or complete driver.
