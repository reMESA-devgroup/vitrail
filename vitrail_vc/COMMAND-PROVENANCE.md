# MSVDX command generation: source provenance addendum

I used the public MIT-licensed PSB/MRST code, observations from my analysis of the historical `psb_drv_video.so`, and research into the MSVDX firmware during development. I'm not claiming this is a clean-room implementation or that I worked exclusively from the public sources. I'm not including the proprietary binary or its disassembly in this repository. These files are my experimental Render Recycle implementation, not the binary's original source. I still don't have a complete origin record for every constant or function.

## Public reference checked

I checked the following files from the public Android source revision `b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489` of Intel/Imagination `psb_video`:

- [src/mrst/psb_H264.c](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/mrst/psb_H264.c) (SHA-256 of decoded source `d6936b9d77d427eb4c62297fe923f72da8bac16c8450fccf869a17f1f95c047f`).
- [src/psb_cmdbuf.c](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/psb_cmdbuf.c) (SHA-256 `7c590bf05f2e762e0f369b664355573edc1a2e337c76ea411341dc89fd97e9cd`).
- [src/psb_cmdbuf.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/psb_cmdbuf.h).

I've retained the Intel/Imagination copyright, license and author notice in the two published command C files. In particular, the 22 VLC register-table data values in `remesa_vaapi_msvdx_state.c` match the public PSB H.264 array exactly, in the same order. SHA-256 of the 22 little-endian uint32 values: `7faab15d9a35fe78f7f658799b9f8d072a9d033984dccba94bee4af2343a253e`. This is independent of the previously documented 520-word VLC codebook. The public command buffer source also demonstrates the SR_SETUP/BITSTREAM_DMA pair and conditional-skip, RENDEC and register-pair operations. These are observed source correspondences, not proof that every bit-field and command layout on MRST transfers to Poulsbo.

## Cross-check with historical drivers

I compiled my VLC register encoder and codebook copier from commit `6dd696275d49c073970f736d9488fde661bd48ec`. The actual 176 bytes of register/value pairs (excluding the command header) and 1,040 bytes of codebook data matched both the Dell `psb_drv_video.so` and the Cisco Cius `pvr_drv_video.so` exactly. I then independently reconstructed the same 1,216 bytes from the public MIT table and headers. The combined SHA-256 is `897054ff3dafb268cc0ea5384e7243cfd2408c6d0da11af9d0dc25a8e92652b0`.

I also matched 12 register offsets using the public hardware headers. The public [`REGISTER_OFFSET` macro](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_offsets.h) adds the address tag `0x04800000`; the [register block offsets](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_defs.h) and [VLC register offset](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_vec_reg_io2.h) account for the full tagged address sequence. See my [MSVDX provenance](../MSVDX-PROVENANCE.md#comparing-the-old-drivers-with-my-implementation) for the exact offsets, binary identities and source links.

I ran my host tests, not the old binaries. This pins down the public source correspondence for the VLC data and those offsets, not every hardware command format or the full driver.

## Review status by component

| Files / feature | Evidence | Remaining to verify |
| --- | --- | --- |
| `remesa_vaapi_msvdx_packet.c/.h` | Source references above; public command-buffer semantic correspondence; local serialization and bounds checks | Exact Poulsbo render-message ID/layout, LLDMA word fields, preload length/address, relocation offsets and source-level attribution for each hardware constant |
| `remesa_vaapi_msvdx_state.c/.h` | Public FE/BE functions, exact 22 pairs and 520 VLC words; register offsets and tag checked against public headers; Intel/Imagination notice retained | Remaining FE/BE bit-field equivalence, RENDEC length/ordering, surface stride and output/reference state templates |
| `remesa_vaapi_surfaces.h` | Existing userspace surface API declarations needed by state module, not an implementation | Full GEM ownership, DMA lifetime, synchronization and kernel side are outside this slice |
| `reference/remesa_vaapi_msvdx_vlc.c` | Exact public 520-word table, original notice | Not firmware; hardware consumption is separate |
| Historical `psb_drv_video.so` | I used this binary as a second reference; the VLC data also matches the public source. [MSVDX-PROVENANCE.md](../MSVDX-PROVENANCE.md) identifies the binary and its SHA-256. | Map which details were inferred from the binary versus public register documentation, and establish acceptable source provenance with reviewers |

The original snapshot SHA-256 is `b2eb06b5fee7829455c5468930d2b84848f6f237a78c71d81ba0565f815937bf`. I added only notices and references to the two original C files; the command logic and header declarations are unchanged. I'm sharing these sources for review, not claiming they're upstream-ready. I'm not distributing the proprietary binary or material from SGX535 3D. I'm not claiming new hardware qualification or legal clearance.

The command test `sh tests/check-commands.sh` builds the original functions (plus their preserved source notices), checks VLC table structure, render message serialization, typed relocation placeholders and negative cases on host. I ran it again, and both the command test and the original host lifecycle test passed. I didn't run hardware or firmware in this comparison.



## Detailed command-by-command audit (draft for review, 2026-12-23)

I distinguish **B** (exact bytes matched in a named binary at a file offset), **P** (public source correspondence), **R** (my current implementation or review record), **A** (my first-person account of historical research, not independently reproduced), and **U** (unresolved origin or equivalence). B is evidence of correspondence, not evidence of the chronological source of my implementation. P can identify a licensed source for a hardware fact without proving that I derived the original implementation exclusively from it. U is not an assertion that the item is proprietary. I cannot reconstruct a complete historical per-command binary attribution from the surviving records.

### Binary identities and scope

| Reference | Identity | Recorded purpose |
|---|---|---|
| D | Dell Poulsbo `psb_drv_video.so`, Intel 5.0.1.0046, ELF32 i386 stripped, 188,948 bytes; SHA-256 `f0103b67f8c7bc522fe67bdb0d0fc47c0e15cd1a08963aebe07e1a1176c6495b` | Historical decompilation and command-behavior reference; exact static data cross-check below. |
| C | Cisco Cius 9.2(2)-49 `pvr_drv_video.so`, ELF32 i386; SHA-256 `26131be781dcc2587ffafd6246ae0517854fae7fcd78897da591e831c71c2ddc` | Independent historical binary comparison of the two contiguous VLC data sequences, not an independently established source for every command. |
| C-alt | `libwrs_omxil_intel_mrst_psb.so` from the Cisco comparison | The two full contiguous sequences were not found. I have no verified hash or per-command attribution here. |

My Dell ZIP copy was identical to D, not an additional independent version. I do not use `psb_dri.so`, SGX userspace shader compilers, or SGX 3D captures as evidence in this video command ledger. I do not attach the OEM binaries or their disassembly. The binary offsets below are offsets in the ELF **file**, not GPU addresses, runtime virtual addresses or decompiler function addresses.

### Exact register/value pairs (B + P)

The prior comparison compiled my encoder and compared the output against D and C, and separately rebuilt the 1,216 bytes from the public PSB table and address headers. The following are the 22 individual pairs, using the public-source-derived address sequence. Each listed file offset points to an eight-byte little-endian address/value pair. The command header is excluded.

| Pair # | Tagged register | Value | Dell file offset | Cius file offset |
| ---: | --- | --- | --- | --- |
| 0 | `0x048008ec` | `0x00026000` | `0x22000` | `0x487e0` |
| 1 | `0x048008f0` | `0x000738a0` | `0x22008` | `0x487e8` |
| 2 | `0x048008f4` | `0x000828f4` | `0x22010` | `0x487f0` |
| 3 | `0x048008f8` | `0x000a312d` | `0x22018` | `0x487f8` |
| 4 | `0x048008fc` | `0x000b5959` | `0x22020` | `0x48800` |
| 5 | `0x04800900` | `0x000c517b` | `0x22028` | `0x48808` |
| 6 | `0x04800904` | `0x000d1196` | `0x22030` | `0x48810` |
| 7 | `0x04800908` | `0x000db1ad` | `0x22038` | `0x48818` |
| 8 | `0x0480090c` | `0x000e21be` | `0x22040` | `0x48820` |
| 9 | `0x04800910` | `0x000e59c8` | `0x22048` | `0x48828` |
| 10 | `0x04800914` | `0x000e79cd` | `0x22050` | `0x48830` |
| 11 | `0x04800918` | `0x000eb1d3` | `0x22058` | `0x48838` |
| 12 | `0x0480091c` | `0x000ed1d8` | `0x22060` | `0x48840` |
| 13 | `0x04800920` | `0x000f09dd` | `0x22068` | `0x48848` |
| 14 | `0x04800924` | `0x000f71e7` | `0x22070` | `0x48850` |
| 15 | `0x04800928` | `0x000001f6` | `0x22078` | `0x48858` |
| 16 | `0x0480092c` | `0x1256a4dd` | `0x22080` | `0x48860` |
| 17 | `0x04800930` | `0x01489292` | `0x22088` | `0x48868` |
| 18 | `0x04800934` | `0x11248050` | `0x22090` | `0x48870` |
| 19 | `0x04800938` | `0x00000002` | `0x22098` | `0x48878` |
| 20 | `0x0480093c` | `0x00002a02` | `0x220a0` | `0x48880` |
| 21 | `0x04800940` | `0x0108282a` | `0x220a8` | `0x48888` |

The 520-word VLC codebook is a separate exact match: D `0x220c0–0x224cf`, C `0x488c0–0x48ccf`, 1,040 bytes each; SHA-256 `251e799f9256dac2055c05ed3e4025c4389feea4ccac1cda4224edfbc202a1b9`. For every word index i in 0…519, its byte offset is D `0x220c0 + 2*i` and C `0x488c0 + 2*i`. The retained public MIT notice and source table are in [the reference file](https://github.com/reMESA-devgroup/vitrail/blob/6dd696275d49c073970f736d9488fde661bd48ec/vitrail_vc/reference/remesa_vaapi_msvdx_vlc.c). Neither matching table alone establishes the origin of the surrounding code or the firmware ABI. The exact data-comparison record is `MSVDX-PSB-Cius-source-correspondence.md`, SHA-256 `75f24aa58fdb7bf2adc169dd215f2172857821bdbbdc9e2b5adcb4413819f194` (retained local evidence; not yet a public reproducibility artifact). I reviewed that record rather than rerunning both OEM binary comparisons for this draft.

### RENDEC: clarification of historical origin (23 December 2026)

I derived the RENDEC encoding used in Vitrail from my analysis of the **MSVDX firmware**, not from the SGX 3D driver and not solely from the public PSB Video driver. This is my account of the historical derivation (A). The public PSB sources provide a related command-family reference (P), but that does not establish that the exact sequential-write encoding in my implementation was independently derived from those sources.

The firmware image previously documented in my MSVDX provenance is version 0.30, 15,564 bytes, SHA-256 `61e799209466adbfbad9202611c3d496e6e253472118870b07f16807d4345c55`. I have not yet established from a contemporaneous record whether that exact image was the one from which I derived RENDEC, nor the instruction addresses or file offsets for that derivation. I will not assign them retroactively. The historical firmware consultation is evidence of exposure, not a license to reproduce firmware expression or a verified clean-room source.

I will keep the exact record format and arithmetic marked unresolved for independent verification: identify the firmware version and SHA-256 associated with the observation, establish the relevant instruction/file range where legally permitted, distinguish observation from recovered implementation, and independently verify a public or approved observation-based specification. I am not publishing the firmware or disassembly here.

### Hardware command and field ledger

I identify the implemented command families in the [packet encoder](https://github.com/reMESA-devgroup/vitrail/blob/6dd696275d49c073970f736d9488fde661bd48ec/vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_msvdx_packet.c) and [state encoder](https://github.com/reMESA-devgroup/vitrail/blob/6dd696275d49c073970f736d9488fde661bd48ec/vitrail_vc/mesa/src/gallium/drivers/vitrail/transport/remesa_vaapi_msvdx_state.c). These source links pin the command-generation commit; public PSB references point to the exact AOSP revision above. "No verified offset" means I cannot name an OEM binary as the historical source of that individual command.

| Command or data / current function | Public correspondence | Dell D | Cisco C | What remains unresolved |
| --- | --- | --- | --- | --- |
| Render message, `render_message_encode`: size/ID/command length/MMU PTD/LLDMA address/context/fence/operating mode/first and last macroblock/flags | P: PSB legacy message families, `dxva_msg.h`, `dxva_cmdseq_msg.h`; legacy kernel message handling | U: no verified offset | U: no verified offset | Exact Poulsbo message ID, size, byte layout, ownership of patched fields and flags; historical source of each field |
| `CMD_SR_SETUP` `0xb0000000`, bit offset, slice bytes | P: PSB H.264 command-buffer operations, `psb_cmdbuf.c/.h` | U | U | Exact Poulsbo flag bits, units, ordering and origin |
| `CMD_BITSTREAM_DMA` `0xa0000000`, low 16-bit length, address | P: `psb_cmdbuf.c/.h` | U | U | Exact width, relocation location and length interpretation |
| `lldma_descriptor_encode`: eight-word descriptor, direction, peripheral width, increments, size, termination, 2D fields | P: candidate public `msvdx_dmac_linked_list.h` and DMA definitions | U | U | Every field/mask and reserved word; no exact descriptor comparison established |
| `h264_preload_descriptors_encode`: save/restore descriptor pair, MTX CDMAT offset `0x350` | P: CDMAT offset verified against `msvdx_mtx_reg_io2.h` | U | U | Transfer direction, byte count, address units, pair order and relocation arithmetic |
| `CMD_REGVALPAIR_WRITE` `0x10000000` and count word (encoder emits `0x10000016` for VLC) | P: register-pair opcode family in public PSB command source | U: header not compared | U: header not compared | Exact count/header semantics separate from matched pairs |
| VLC register writes, `h264_vlc_registers_encode`, payload only | B+P: table above; PSB H.264 array and public register offset/tag headers | B: `0x22000` (176 B) | B: `0x487e0` (176 B) | Original chronology unknown; complete surrounding record unverified |
| `CMD_CONDITIONAL_SKIP` `0x80000000`, skip-on-context-switch bit, `CMD_DMA` `0xc0000000`, size mask `0xffff`, `h264_vlc_setup_encode` | P: conditional-skip and DMA concepts from PSB command source | U | U | Prelude, count, chaining, address zero placeholder and conditional semantics; matched VLC payload does not validate them |
| VLC table payload `h264_vlc_table_copy` | B+P exact 520 LE16 public table | B: `0x220c0` (1,040 B) | B: `0x488c0` (1,040 B) | Runtime loading/consumption separate |
| RENDEC sequential write, `rendec_write`: `((2*words-1)<<16)|((reg/4)<<4)|3` | A: I derived the encoding from MSVDX firmware analysis; P: related RENDEC operations in `psb_cmdbuf.c` (not established as the derivation source) | U: no Dell file offset established | U: no Cisco file offset established | Specific firmware hash, instruction/file offsets, exact record encoding, register units, length arithmetic and sequence independently unresolved |
| `legacy_stride_mode`, surface stride/pitch | P: public PSB `psb_surface.c` and H.264 code | U | U | Exact stride enumeration, bit mapping, unsupported pitches |
| FE entropy control `0x080c`, SPS `0x0a00`, PPS `0x0a04`, current picture `0x0a08`, SLICE0 `0x0a0c`, SLICE1 `0x0a10`, SLICE2 `0x0a18`, `baseline_frontend_encode` | P: seven register offsets checked; `psb_H264.c` provides coding-field semantics and slice-type mapping | U for each register command | U for each register command | Bit positions, flags, ordering, template and exact hardware equivalence |
| BE entropy control `0x0810`, BE SPS `0x0ad8`, `baseline_backend_encode` | P: offsets checked; PSB picture parameter and RENDEC builders | U | U | Actual packed BE fields and ordering; colocation size and relocation formulas are unresolved |
| Output/display/picture state `0x1000`, slice state `0x1400`, `baseline_output_encode` | P: public command register/header and PSB surface/H.264 semantics | U | U | Exact ten-word output block, pitch and reconstructed surface format, intra buffer and luma/chroma relocation offsets, reference cache fields |
| Weighted factors `0x1200`, `baseline_weights_encode` | P: public register offset matched; H.264 weight/offset semantics | U | U | 64-dword layout, signed field widths and ordering; exact variant origin |
| Reference picture list `0x0b3c`, reference surfaces `0x1100`, `baseline_references_encode` | P: public H.264 reference-picture and surface semantics | U | U | Exact register block, list encoding and padding `0xff`, sentinel `0xdeadbeef`, colocated/ref relocation order and offsets |
| Resource/relocation validation, `relocation_validate`, typed roles, zero placeholders, range checks | R: current host-side implementation and test contract; see the separate public UAPI | U: no binary attribution | U: no binary attribution | Design history and AI contribution per function are not fully recorded; this is not a claim of independent authorship |
| Tagged register base `0x04800000` and VLC base `0x08ec` | P: `REGISTER_OFFSET`, `msvdx_defs.h`, `msvdx_vec_reg_io2.h` | B only as part of VLC address/value payload | B only as part of VLC address/value payload | Other uses of the tag not established by that exact match |

Public header candidates to audit individually: [psb source tree](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/), particularly `hwdefs/msvdx_vec_h264_reg_io2.h`, `hwdefs/msvdx_cmds_io2.h`, `hwdefs/msvdx_mtx_reg_io2.h`, `hwdefs/msvdx_dmac_linked_list.h`, `dxva_msg.h`, `dxva_fw_ctrl.h` and `fwrk_msg_mem_io.h`. I have not independently checked every field or license in these candidate headers in this review. They are research leads, not completed attribution.

### Reproducible next steps

For each U entry I will record a public file, pinned revision, symbol, mask/field, license and exact source comparison, or label it unsupported. If no licensed public equivalent exists, I will use a distinct observation/specification process and an independently implemented encoder. I will not infer a historical binary source merely because a literal occurs in an ELF. Where a binary comparison is appropriate, I will record its SHA-256, exact file range, endian interpretation, context, exact or partial match, and the public equivalent; an ambiguous match is not an attribution. I will attach raw experiment metadata and a reproducible public-source test rather than publish proprietary disassembly.

The test claims here are limited to the published review slice and historical comparison. I will not infer legal clearance or hardware validation of the entire command stream from an exact VLC match. This expanded ledger supplements the original provenance rather than replacing its disclosures. See [MSVDX-METHODOLOGY.md](../MSVDX-METHODOLOGY.md) for the proposed future clean-room procedure.

