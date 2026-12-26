# FIRE #3 — RGB triangle, 0011 physical fixture

**Target:** Intel GMA 500 / PowerVR SGX535 rev121, Dell Inspiron Mini 12. Historical measurement: 17 December 2026, not R241 and not a conformance result.

This directory contains the exact MIT-licensed application used for a retained native FBO draw, its declared vertex input, the captured framebuffer, a portable mathematical verifier and the scoped evidence. It is an application-level reproduction harness, **not** a standalone native driver, firmware, or a complete USSE/PDS/VDM encoder. The private matching kernel/userspace still requires source and redistribution review. No proprietary runtime or device firmware is included.

## Inputs and observed output

- `pair-full1280.c`: exact archived application source; SHA-256 `746db89f7010892d28d9312ae098b1bd99e12d6474810cf70ec5e7ef9786a314`.
- `vertices-f32le.hex`: three 32-byte rows, position XYZW followed by color RGBA. These are the **declared GL vertex inputs**, not GPU command packets; no index buffer (glDrawArrays).
- `pixels.rgba.gz`: physical FBO readback, 1280 × 800 × 4 bytes, RGBA8, bottom-left first. This is not a screen capture and contains only the isolated triangle and transparent black background.
- `verify_readback.py`: standalone offline verifier. It checks the stored hash and independently calculates expected RGB values from pixel-center barycentric weights.
- `EVIDENCE.md`: source hashes and scoped historical results.

The 96-byte input is little-endian float32. The vertices have window XY coordinates (320,200), (960,200), (320,600), Z=0.5 and W=1, with red, green, blue respectively and alpha=1. For a pixel center at (x+0.5,y+0.5) the barycentric weights are G=(x+0.5−320)/640, B=(y+0.5−200)/400, R=1−G−B. A transparent black clear precedes the draw. The small edge-band is excluded from the original color comparison, and coverage is tracked separately.

## Verify the archived work without GPU access

```sh
python3 verify_readback.py pixels.rgba.gz --archived
```

The original comparison observed 124,425 interior and 892,375 exterior pixels, zero mismatched channels passing its ±1-byte tolerance; 128,000 nonzero pixels. The verifier also checks coverage bounds, alpha and the raw RGBA hash.

## Build the application

Requires public EGL/GLES2 development headers and libraries:

```sh
cc -Wall -Wextra -Werror -O2 pair-full1280.c -lEGL -lGLESv2 -o pair
```

The archived executable uses a **specific experimental window-coordinate input convention**. Only run with the corresponding qualified reMESA 0011 userspace/kernel profile and the matching native driver options; do not run it against a stock OpenGL implementation or replace the installed kernel. The application refuses root, requires a reMESA SGX535 renderer name, and expects `REMESA_HRE_FIRE3_WINDOW_POS=1`. The original runner used an isolated test boot and a matching EGL environment. For an explicitly configured, matching environment the invocation is `./pair one draw`; it writes `pixels.rgba` in the current working directory. An independent driver with standard clip-space vertex input needs a correspondingly adapted test rather than the private window-coordinate convention.

The public source is an independently reproducible **application and data fixture**. Native binaries and complete native packet grammar are deliberately separated until their source provenance is verified. The recorded hardware result does not guarantee identical behavior from a different revision. The original 0011 test restored the stock boot afterwards; no new physical run is asserted by this commit.
