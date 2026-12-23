# Vitrail 3D review

I have published a small selection of texture helpers and tests, and a portable [R110 review subset](review/) covering resource ownership, internal device interfaces, checked layout and legacy diagnostic packet validation. This is not the complete Gallium driver, SGX compiler, PDS or rasterizer.

- [Independent SGX535 driver handbook](BUILDING-AN-SGX-DRIVER.md)
- [Architecture and data-flow diagrams](../ARCHITECTURE-DFD.md)
- [Source snapshot and exact identities](../SOURCE-SNAPSHOT.md)

Run the portable review smoke fixture on a Linux workstation:

```sh
sh vitrail-3D/review/check-review.sh
```

This exercises host-side layouts, packet bounds and resource lifetime transitions. It does not issue DRM commands, execute shaders on SGX or imply physical GPU support.
