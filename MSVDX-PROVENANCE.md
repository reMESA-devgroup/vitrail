# MSVDX provenance

MSVDX is the hardware video decoder. Overlay2 is a separate display path for presenting video surfaces; it is not the decoder. This branch contains neither implementation nor firmware.

The [legacy MSVDX provenance record](https://github.com/reMESA-devgroup/vitrail/blob/8950ef22d4ca2e70217c50ec3e558f6fd0a650e0/docs/msvdx-provenance.md) identifies the Mesa 25.2.0 VA-API frontend and Gallium integration, the kernel source notices, and the H.264 VLC table referenced from historical Intel/Imagination Android `psb_video`, commit `b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489`, file `src/mrst/psb_H264.c`. Those records are about the earlier implementation. Preserve their file-level notices in future imports.

The proprietary firmware used in historical hardware tests is an external component. It is not bundled here and this document grants no redistribution permission. A successful hardware decode or Overlay2 presentation test establishes only the tested path, not general zero-copy, codec coverage, or release readiness.
