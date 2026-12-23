# Vitrail 2D review

The 2D engine is distinct from SGX535 3D and MSVDX video decoding. The selected R110 review material includes the [typed copy request](../vitrail-uapi/review/remesa_twod_copy_uapi.h) and [kernel reservation/fence synchronization](../vitrail-krn/review/remesa_render_sync.inc).

The copy/fill hardware encoders and full integration are not published in this selection. A successful typed copy requires independent physical pixel and retirement validation; these interfaces alone provide no such proof. See the [2D coexistence DFD](../ARCHITECTURE-DFD.md#dfd-6--native-2d-and-coexistence).
