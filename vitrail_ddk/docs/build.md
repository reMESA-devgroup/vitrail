# Build, runtime pairing and recovery

## Build scope

Use the complete paired source for the revision under test (R133 is the reference baseline), not a standalone copy of the Vitrail directory or this manual. Build in a separate directory. Source says Mesa 25.2.0, with gallium-drivers option vitrail or sgx535 both selecting the Vitrail integration. Exact compiler, cross-file and dependencies are recorded in the revision build evidence. Use a native i386 or verified cross toolchain; never accidentally build an amd64 runtime for the Atom.

Typical example (source-derived, not a newly tested universal installation command):

```sh
cat tree/VERSION
meson setup build-3d tree \
  -Dgallium-drivers=vitrail \
  -Dvulkan-drivers=[] \
  -Dplatforms=x11,wayland \
  -Degl=enabled -Dgles2=enabled -Dglx=dri
ninja -C build-3d
```

Inspect actual Meson options at the pinned tree, supply the tested cross-file where needed, and confirm ELF32 DRI/EGL/GLES libraries. R138 compiled the complete i386 Mesa candidate with X11, Wayland, GLX, EGL and GLES2; the paired runtime loaded on the Mini. This example is not a claim that a fresh system has all dependencies. No system install or fallback renderer is authorized by this guide.

## Kernel build only

```sh
uname -r
uname -m
make -C /lib/modules/"$(uname -r)"/build M="$PWD/kernel" ARCH=x86 modules
file kernel/remesa_gma500gfx.ko
modinfo -F vermagic kernel/remesa_gma500gfx.ko
modinfo -k "$(uname -r)" -F vermagic gma500_gfx
```

kernel/dkms.conf has AUTOINSTALL=no, experimental package remesa-gma500gfx, historical package version 7.6.10+r105-test and 32-bit x86 build restriction. kernel/build-dkms.sh checks exact prepared headers, module identity, ELF32 and vermagic. Do not relax checks to repair packaging quirks; compare the generated UTS_RELEASE and exact target release. The R138 paired kernel source built for 6.1.0-53-686-pae (Debian 6.1.187-1) using GCC 12.2.0-14+deb12u1, 304/304 imported symbol CRCs matched. The build had 13 warnings including stack usage warnings, not zero warnings. No physical load on that tester.

## Recovery and qualification

Retain the stock module and default boot, and prepare a separate isolated test entry. Never force remove/load a module, override vermagic, change the boot default incidentally, or bind two drivers to the same PCI device. Confirm current kernel, module identity/binding, render node, PCI device, AC power and adequate disk. Use the revision-specific runtime in an isolated process/graphics environment before any system installation. Running a passed build on a new GPU/kernel is a new experiment.

Keep runtime SHA-256, source manifest, compiler and module SHA/BuildID paired. If execution is uncertain, stop and retain any hardware-accessible objects. General DKMS user installation, recovery, distro kernel updates and other devices remain pending.

## Reproducible build identity and paired components

A Mesa userspace module compiled with a new toolchain may require newer glibc, C++ runtime or loader symbols even if it targets i386. A tester on Debian 12 may therefore be unable to load a binary built on a newer distribution. Inspect the actual ELF architecture and required library versions, preserve compiler and dependency versions, and keep loader modules paired with their matching core. An exact kernel module build must match target headers, vermagic, and applicable symbol versioning; these checks provide compile-time/ABI confidence but not device execution proof.

A release archive needs the corresponding sources, license notices, dependency and recovery instructions, hashes and scope of verified results. Avoid embedding private account data, API tokens or machine-local credentials in an application test package. A stock recovery boot and original display driver should remain available. For the public reference build, the host-only C checks are independent of the private Mesa runtime and should remain runnable on a normal Linux development machine.
