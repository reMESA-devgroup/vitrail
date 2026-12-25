# 06 — Build, integrate and qualify step by step

## A. Portable contracts

Use a Linux workstation with a C11 compiler, POSIX shell and libc.

~~~sh
git clone https://github.com/reMESA-devgroup/vitrail.git
cd vitrail
sh vitrail-3D/beta-core/check.sh
sh vitrail-2d/beta-core/check.sh
sh vitrail-3D/review/check-review.sh
~~~

The first script tests shader storage, texture lifetime, cube upload layout and render-pass lifecycle. The 2D script checks field packing. None opens DRM or rasterizes a scene. Test sampler/view sources separately against matching Gallium headers and built auxiliary/utility archives:

~~~sh
python3 vitrail-3D/beta-core/check-gallium.py /path/to/mesa-build
~~~

The archived Mesa 25.2.0 host build passed 40 sampler-metadata and 72 texture-binding cases. This does not test GPU sampling.

## B. Mesa integration

Start from official [Mesa 25.2.0](https://gitlab.freedesktop.org/mesa/mesa/-/tree/mesa-25.2.0), the historical development baseline. Use matching Gallium and NIR headers. Integrate the semantic layers into a separate driver target and preserve their notices. The public source selection does not provide a standalone Meson target: complete the verified native compiler, command producers and kernel contract before trying to build/install a full driver.

## C. Kernel integration and target identity

The kernel fragments in the repo are not a loadable module. Parent DRM must own the PCI resources. Preserve the default recovery boot. Only enable a reviewed revision-specific backend with MMU and resource ownership, command verification, 2D/3D serialization, IRQ retirement and fault recovery.

~~~sh
lspci -nn -s 00:02.0
uname -r
ls -l /dev/dri
~~~

Do not replace an active graphics module or use raw userspace MMIO. Match the exact kernel ABI. Mini 12 antiX i386 and VAIO P Debian 12 i386 need separately paired kernel/userspace packages.

## D. Physical validation

Start on one GPU owner, with a controlled render target. Record exact input/output hashes, format, extent, actual completion, untouched exterior and pixel comparison. Run actual application movement/presentation rather than accepting successful initialization. Keep official dEQP/Piglit case names; record PASS/FAIL/NOT_SUPPORTED/NOT_RUN separately. Host and QEMU are never hardware evidence.

## E. Distribution

Include exact source, notices, limitations, validated target and recovery instructions with any distributed binary. The full chipset and power-management work is a separate delivery. This source review does not install a module or alter boot, and defines no performance benchmark or claim.
