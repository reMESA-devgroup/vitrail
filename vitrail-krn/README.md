# Vitrail kernel review selection

Selected sources under [review/](review/) are actual R110 kernel integration fragments, not a complete out-of-tree module.

- [GEM scene packet preparation](review/remesa_gem_scene_packet.inc): validates metadata and resolves owned backing for the existing retained job preparation path. Other kernel validators, types, inclusion context and hardware-specific execution are not included.
- [Reservation synchronization](review/remesa_render_sync.inc): kernel fence ownership and non-blocking reservation acquisition for typed 2D copy work, including retention when issuance is uncertain.

These files are GPL-2.0-only, with original SPDX declarations. See [source snapshot](../SOURCE-SNAPSHOT.md), [license text](../LICENSES/GPL-2.0-only.txt) and [architecture](../ARCHITECTURE-DFD.md). They are not a loadable kernel module or a stable DRM interface.
