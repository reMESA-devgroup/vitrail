# Vitrail — MSVDX on Poulsbo: source provenance

Here's what I used to get H.264 hardware decoding working on my Dell Inspiron Mini 12 with Intel GMA 500 (Poulsbo/US15W).

This page is specifically about MSVDX, not SGX535 3D. My video backend uses Mesa/Gallium and a modified Linux kernel driver. It isn't part of upstream Mesa yet.

I wrote this so people can see what I used, where the code came from, what firmware I'm loading, and what actually worked on my Mini.

I'm not claiming that this is a clean-room implementation or making any legal determination.

For the rest of my research, see [PROVENANCE.md](PROVENANCE.md).

## Linux DRM

I started with Linux's existing gma500 driver.

The reviewed `psb_drv.c` carries GPL-2.0-only and retains the original Intel Corporation and Tungsten Graphics copyright notices.

- [Linux v5.10 gma500](https://github.com/torvalds/linux/tree/v5.10/drivers/gpu/drm/gma500)
- [antiX kernel audit](kernel-5.10.240-antix-audit.md)

I haven't established the exact upstream import commit for every file in my experimental kernel module.

## MSVDX kernel driver

The experimental kernel driver adds:

- Command submission
- Resource ownership
- Command validation
- Queue and fence handling
- Interrupt handling
- Engine recovery
- Firmware loading

The reviewed implementation files carry GPL-2.0-only.

I used the [historical Poulsbo MSVDX kernel driver](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_msvdx.c) as a reference for understanding communication between the host and firmware.

Matching register values alone doesn't establish where an implementation came from.

## Userspace ABI

The reviewed MSVDX and video-buffer ioctl headers match their userspace copies byte for byte.

The MSVDX UAPI header carries the MIT license. The implementation files and exported declarations retain their respective copyright and licensing notices.

## Mesa and Gallium

I used [Mesa 25.2.0](https://docs.mesa3d.org/relnotes/25.2.0.html) as the original baseline for the video backend.

The driver uses Mesa's VA frontend and Gallium interfaces. The backend lives under `src/gallium/drivers/`.

The 16 backend C files inspected in the reviewed candidate carry the MIT license.

I'm keeping the original copyright and contributor notices throughout the Mesa source tree.

## H.264 VLC table

The 520 words in `transport/remesa_vaapi_msvdx_vlc.c` match the original Intel/Imagination MRST codebook.

Original source:

- [Intel/Imagination psb_H264.c](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/mrst/psb_H264.c)

SHA-256 of the 520 little-endian 16-bit words:

`251e799f9256dac2055c05ed3e4025c4389feea4ccac1cda4224edfbc202a1b9`

This is MIT-licensed third-party data. It's not firmware, and I'm not claiming that I created this table.

The original Intel and Imagination Technologies attribution and permission notice are retained.

### Comparing the old drivers with my implementation

I also checked the VLC register table, not just the codebook. I built the command-generation code from [the published review snapshot](https://github.com/reMESA-devgroup/vitrail/commit/6dd696275d49c073970f736d9488fde661bd48ec) and compared the bytes it produced against two historical drivers:

| Data | Dell `psb_drv_video.so` | Cisco Cius `pvr_drv_video.so` |
| --- | --- | --- |
| 22 register/value pairs (176 bytes) | 176/176, offset `0x22000` | 176/176, offset `0x487e0` |
| 520 VLC words (1,040 bytes) | 1,040/1,040, offset `0x220c0` | 1,040/1,040, offset `0x488c0` |

That's **1,216 bytes matching exactly** in both binaries. I reconstructed the same bytes independently using the MIT-licensed `psb_H264.c` table and public register headers. The SHA-256 of the combined bytes (without the command header) is:

`897054ff3dafb268cc0ea5384e7243cfd2408c6d0da11af9d0dc25a8e92652b0`

I also matched 12 register offsets against the public headers, including the FE/BE H.264 controls, VLC table base, weighted factors and MTX CDMAT. The public `REGISTER_OFFSET` macro describes the same `0x04800000` address tag.

- [msvdx_defs.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_defs.h)
- [msvdx_offsets.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_offsets.h)
- [msvdx_vec_reg_io2.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_vec_reg_io2.h)
- [msvdx_vec_h264_reg_io2.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_vec_h264_reg_io2.h)
- [msvdx_cmds_io2.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_cmds_io2.h)
- [msvdx_mtx_reg_io2.h](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/hwdefs/msvdx_mtx_reg_io2.h)

I used both the public PSB/MRST implementation and observations from the historical driver binaries during development. The public source independently accounts for these specific values and their address format; I don't need to distribute the binaries or their disassembly to document that.

Both host review tests passed. I did not execute the old drivers or submit these tests to the hardware. This is evidence for the origin of these particular data structures and register values, not a claim that every command template or function in my driver has been independently audited.

For the command generators and the remaining checks, see [COMMAND-PROVENANCE.md](vitrail_vc/COMMAND-PROVENANCE.md).

## Reviewed source snapshots

The experimental Render Recycle source snapshot:

SHA-256:

`b2eb06b5fee7829455c5468930d2b84848f6f237a78c71d81ba0565f815937bf`

The later EACCES policy change was reviewed separately.

SHA-256:

`533f5f50b90d9b7af6317d6ef430846e586bb40d9453c146075d1de57cd138d0`

These hashes identify the specific artifacts that were reviewed. They don't establish that those artifacts correspond to a public Git commit or that everything in them has been qualified.

Matching the VLC table also doesn't establish the origin of every command block, descriptor template or constant used by the validator.

Some of those still need individual source-level attribution.

I've used AI extensively during development, research and debugging. I've documented that in [PROVENANCE.md](PROVENANCE.md).

I don't have a complete record of the authorship or model inputs for every individual function.

## Old binaries and OEM drivers

### psb_drv_video.so

I looked at historical Dell OEM driver packages and `psb_drv_video.so` to understand how the original driver communicated with MSVDX.

The shared object is identified in my research notes as VA ABI 0.29.

SHA-256:

`f0103b67f8c7bc522fe67bdb0d0fc47c0e15cd1a08963aebe07e1a1176c6495b`

Neither the original shared object nor the Dell OEM packages are needed to build my driver.

I'm not publishing Dell or Intel OEM implementation code or disassembly here

I don't have a separate generic Intel Windows 7 driver package to list as a source.


### Cisco Cius pvr_drv_video.so

I also used the historical Cisco Cius video driver as a comparison reference. The tested `pvr_drv_video.so` is an i386 ELF shared object from the Cisco Cius 9.2(2)-49 package.

SHA-256:

`26131be781dcc2587ffafd6246ae0517854fae7fcd78897da591e831c71c2ddc`

The VLC codebook and tagged register pairs matched the Poulsbo binary and the public-source reconstruction above. I am not claiming that the Cius driver is interchangeable with the Mini's driver, or that its other command sequences are identical. I am not distributing this binary.

## MSVDX firmware

The experimental driver loads the external MSVDX firmware from:

`/lib/firmware/remesa/msvdx_fw.bin`

The firmware is needed for hardware decoding, but not for building the driver or running host-side tests.

Recorded firmware size: 15,564 bytes.

SHA-256:

`61e799209466adbfbad9202611c3d496e6e253472118870b07f16807d4345c55`

The firmware image and its Intel binary-use notice match the historical ALT Linux firmware package examined during my research

The kernel driver's license does not apply to the firmware.

- [linux-firmware proposal](https://lore-kernel.gnuweeb.org/linux-firmware/CAFGNeahvpgX%2BMfxezR5FGtTaFC_c63BEzqgS9uXm31-6mu8dXw%40mail.gmail.com/T/)

As far as I know, the proposal hasn't been merged

That doesn't mean it was rejected, and I'm not claiming that redistribution has been approved.

Note: There is also the resident ESONOCA firmware and the PRISMA firmware, In this case, I created these myself, and the proprietary firmware license does not cover them. 
## Other references I used

### MSVDX

I used the historical Intel/Imagination `psb_video` userspace and libva as references for understanding H.264 command submission, slices, bitstream handling and reference pictures.

- [Historical psb_video source](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/)
- [libva](https://github.com/intel/libva)
- [Historical PSB kernel driver](https://github.com/gregkh/psb-kmp/tree/98b5307e5158a9ac401b29128ddd1184ae06b4d7)

The original `psb_video` code supports more than one chipset. I don't assume that every register definition applies to Poulsbo.

The historical PSB kernel driver was also useful for understanding firmware completion messages and fences.

### Poulsbo display and Overlay2

I used the Intel SCH datasheet and historical EMGD Overlay2 code to understand the display and scanout side of Poulsbo.

- [Intel SCH datasheet](https://www.mouser.com/pdfdocs/82US15Wdatasheet.pdf)
- [Intel EMGD Overlay2 source](https://github.com/EMGD-Community/intel-binaries-linux/blob/e6884ec2eaaf1afe88d5ff9dd44d70403525be5b/drm/emgd/video/overlay/plb/ovl2_plb.c)

Overlay2 is the display path. It isn't the MSVDX decoder itself.

### SGX535

This is a separate part of my research.

I consulted Linux's gma500 driver, historical Intel EMGD and IEGD material, public PowerVR Series5 DDK references and Garnet's USSE disassembler.

Garnet's work is also credited in my [older repo](https://github.com/gabrieelgama/poulsbodriver).

Old Dell drivers and legacy binaries were used as comparison material

See [PROVENANCE.md](PROVENANCE.md) for more details about the 3D side.

### MTX

I also spent time researching the MTX processor inside MSVDX.

Some references I consulted:

- [TRACE32 META manual](https://www2.lauterbach.com/pdf/debugger_meta.pdf)
- [META/MiniM instruction reference](https://docs.alexrp.com/metag/meta_htp_insns.pdf)

Consulting these documents alone doesn't establish that I successfully disassembled the MSVDX 0.30 firmware.

## My private research tools

- **reMESA Private Qualify Suite** — my private hardware qualification and testing tools.

## Hardware limitations

Poulsbo's shared memory bandwidth is a real problem when decoding HD video...

Figure 10 in the [Intel Technology Journal](https://www.intel.com/content/dam/www/public/us/en/documents/research/2009-vol13-iss-1-intel-technology-journal.pdf#page=16) shows PCIe write throughput dropping during 720p24 hardware decoding.

Intel attributed those drops to memory bandwidth.

That doesn't establish a universal 30 FPS hardware limit for MSVDX ( But that's probably true, 50fps 1080p is a HUGE WORK for a 2008 chipset) 

Intel's [US15W video decoding paper](https://manuals.plus/m/c16d5cca98cc4704e057c81825c1a59223ca021df9b726dae47decfb674fbc84) lists different maximum decoding rates depending on the codec and resolution.

I prefer testing these things on my Mini instead of assuming that every historical limitation applies to my implementation.

## Hardware results

After spending way too much time dealing with corrupted frames (only 4💀), memory management and MMU faults, I finally got continuous H.264 hardware decoding working on my Mini.

The corrupted RGB burger and the MMU fault are gone (I hate my life, it was just a bit off) 

Potato500's MSVDX can finally decode video continuously  :D

That doesn't mean every codec, profile, resolution or presentation path is fully supported. I'm documenting the results as I test them.

Codecs other than H264 high, main, constrained baseline are excluded because, let's face it, who uses them these days? 

## Final notes

I want people to be able to understand where this driver came from and what I actually did to get it working.

I'm keeping the historical references, original copyright notices, firmware information and AI assistance disclosures here for that reason.

Getting something working on real hardware doesn't automatically establish its licensing or source provenance.

There's still work to do
