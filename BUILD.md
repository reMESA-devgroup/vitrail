# Build and integration status

> [!WARNING]
> The public branch is a collection of experimental review sources, not a complete standalone Mesa or Linux checkout. It cannot yet be installed as a complete driver. The selected source files and headers deliberately omit unreviewed dependencies and hardware encoders.

## Development environment

A common development path is a Linux workstation with Git, GCC/Clang, Meson, Ninja, Python, pkg-config, the target libdrm/libva headers and a matching i386 cross toolchain. Linux kernel builds require the target kernel configuration and headers. Follow the versioned cross-build examples in the handbooks:

- [SGX535 3D build guide](vitrail-3D/BUILDING-AN-SGX-DRIVER.md)
- [MSVDX build guide](vitrail_vc/BUILDING-AN-MSVDX-DRIVER.md)
- [DDK organization](vitrail_ddk/README.md)

The historical Vitrail Mesa baseline is 25.2.0. The experimental kernel target has included antiX 5.10.240 on the Mini 12; other kernel versions require a distinct matched build and qualification. Do not install a module built for another kernel ABI.

## What the public tree can validate

Build and run the small independent fixtures whose inputs and dependencies are present. The public MSVDX review slice provides its own host scripts; the 3D review slice contains texture and resource helpers. See [TESTING.md](TESTING.md). Kernel fragments under `vitrail-krn` are source review material, not a loadable module.

Do not treat placeholder directories as an installed driver. No root-level install script is supplied, and this repository does not install vendor firmware. Keep installation and test packages paired with exact source and build identities when a qualified release becomes available.
