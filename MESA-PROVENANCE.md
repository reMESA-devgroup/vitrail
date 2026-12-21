# Vitrail — Mesa source provenance

(This one didn't take that long, thankfully.)

This page documents the Mesa source code I used for Vitrail's userspace integration, including the SGX535 graphics driver and the MSVDX video decoding backend.

## Mesa baseline

I used [Mesa 25.2.0](https://gitlab.freedesktop.org/mesa/mesa/-/tree/mesa-25.2.0) as the baseline for my experimental userspace implementation.

The integration uses Mesa's existing infrastructure, including:

- Gallium
- NIR
- EGL
- GLX
- Gallium Video
- VA-API frontend
- DRM loader infrastructure

I'm keeping the original copyright, authorship and licensing notices throughout the Mesa source tree.

## MSVDX and Gallium Video

I used Mesa's existing Gallium Video interfaces and VA-API frontend to implement hardware-accelerated H.264 decoding through Poulsbo's MSVDX engine.

The 16 backend C files inspected in the reviewed experimental candidate carry the MIT license.

For the H.264 VLC table, I used the original Intel/Imagination MRST codebook:

- [Intel/Imagination psb_H264.c](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/mrst/psb_H264.c)

All 520 little-endian 16-bit words match the original table.

SHA-256:

`251e799f9256dac2055c05ed3e4025c4389feea4ccac1cda4224edfbc202a1b9`

This is MIT-licensed third-party data, not an original table I created.

The original Intel and Imagination Technologies attribution and permission notice are retained.

The MSVDX backend uses an experimental kernel UAPI. Neither the backend nor its experimental UAPI is part of upstream Mesa or Linux.

The external MSVDX firmware has its own licensing terms, separate from Mesa and the kernel driver.

There are also two separate firmware projects, ESONOCA (resident firmware) and PRISMA (experimental MSVDX firmware). Neither should be confused with the original MSVDX 0.30 firmware.

See [MSVDX-PROVENANCE.md](MSVDX-PROVENANCE.md) for more information about the video decoding implementation, firmware and historical references.

## My private research tools

I also use separate tools for hardware research, debugging and qualification:

- reMESA Private Qualify Suite
- MiniM Disassembler & Assembler

The MiniM disassembler is related to my research into the MTX processor inside MSVDX, including the ESONOCA and PRISMA firmware projects.

These are separate research tools, not components of Mesa's shader compiler or Gallium Video infrastructure.

### MiniM references

Some of the references I consulted:

- [TRACE32 META manual](https://www2.lauterbach.com/pdf/debugger_meta.pdf)
- [META/MiniM instruction reference](https://docs.alexrp.com/metag/meta_htp_insns.pdf)

I'm listing these references for transparency. Consulting them doesn't establish the provenance of every instruction decoder or firmware implementation.

The MiniM disassembler and its firmware research are separate from Mesa's source code.

## AI assistance

I estimate that approximately 61% of Vitrail's code was generated with AI assistance.

However, the AI-generated implementation was based on technical implementation summaries provided to the AI, rather than simply asking it to write a graphics driver from scratch.

These summaries described the intended implementation, hardware behavior, architecture, interfaces, requirements and technical constraints.

AI was used to translate these technical descriptions into code, as well as to assist with debugging, testing, integration and documentation.

The technical summaries were part of the implementation process. They do not replace the original source references, licensing requirements or hardware validation.

The 61% figure is my current estimate, not the result of a formal line-by-line authorship audit.

I don't have a complete authorship or model-input record for every individual function, and I'm not claiming that all generated code has undergone independent review.

I'm documenting this because I want to be transparent about how Vitrail was developed.

See [PROVENANCE.md](PROVENANCE.md) for more information about my research sources, development process and implementation boundaries.

## Current repository status

At the time of writing, I haven't published the Mesa source code or integration patches on the `vitrail-ng` branch.

Mesa 25.2.0 is the historical release baseline I used. That doesn't mean every experimental worktree was identical to the original release.

When I publish the implementation, I'll include the exact upstream baseline commit, original source paths, local modifications and applicable file-level licensing notices.

## Other documentation

- [PROVENANCE.md](PROVENANCE.md)
- [MSVDX-PROVENANCE.md](MSVDX-PROVENANCE.md)

I'm keeping the Mesa source inventory, hardware research and firmware provenance separate so people can understand what actually went into each component.

Getting something working on real hardware doesn't automatically establish its source provenance or licensing😄
