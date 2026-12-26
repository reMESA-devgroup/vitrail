# Physical evidence — 0011

The following lines are a sanitized summary from the historical run, whose archived files were checked against their recorded SHA-256 values (11/11). This is not a new run. The renderer used the native path, not the software geometry, hybrid or direct-FS alternatives. The log also contains a successful CPU-vertex candidate **compilation**; the selected draw route explicitly reports cpu_geometry=0. No claim about other shader paths follows from this case.

```text
LINK_PASS
HRE_NATIVE_USSE_CANDIDATE stage=VS errno=0 bytes=72 temp=0 pa=8 sa=0 textures=0 exports=8 dispatch=unqualified
HRE_NATIVE_USSE_CANDIDATE stage=FS errno=0 bytes=72 temp=2 pa=4 sa=0 textures=0 exports=4 dispatch=unqualified
HRE_DRAW_ROUTE route=8 reason=0 errno=0 native_candidate=1 native_executable=1 name=native sampled=0 hybrid=0 direct_fs=0 cpu_geometry=0 depth=1
HRE_NATIVE_BATCH_SUBMITTED draws=1
HRE_NATIVE_COLOR_READBACK_MAP bytes=4096000 epoch=2
PIXELS full1280 interior=124425 outside=892375 nonzero=128000 mismatches=0
```

The draw is a 1280×800 offscreen FBO; its RGB channels vary spatially. The original kernel experiment also reported depth changes on precisely 128,000 samples. The archived RGBA readback is included, not native command buffers, binaries or firmware.

| Artifact | SHA-256 |
| --- | --- |
| Archived application source | 746db89f7010892d28d9312ae098b1bd99e12d6474810cf70ec5e7ef9786a314 |
| Declared vertex data, 96 bytes, hex decoded | 69979dfd196520754c7c16639151e49586503cc8c99c6351b9790bc57b03d0e1 |
| Raw RGBA 4,096,000 bytes | 4f761a2045e858912ae915e75f9c88e6186934dbfa04303adf91633d65931109 |
| BGRA conversion, same pixel order | acac7ddd2c540aea557287a9551fd38667b69542fffb58a016b2502538ca8331 |
| Compressed RGBA fixture | a74131e3926406df5b47643c5002cfa01cff6d2d3685573e7a9571aecd5f1a28 |
| Historical runtime archive (not included) | f72d94cdc4e5889ede1d7117a9f81f96f3c557fd8a49c9a6b643df2240678b58 |
| Historical Mesa source archive (not included) | c7c60c48c2b9b20e58b54e4125383b060378c8bf86490729ee6661f12483fe40 |
| Historical kernel source archive (not included) | 87508692c3ca42657a3362826214cfae34aa9fd77c009ab921e89f65873272af |
| Historical kernel test archive (not included) | f2203eebc56cfb1c7d6036953363334804954175ba21cb8099bfdb1937a16123 |
| Historical physical log archive (not included) | c9d9ce33f0c7830c4615d8fc0e2deb6451729ccd98f0f02e51f33f52ca460f0d |

Historical experiment source has an MIT SPDX identifier. The application only includes public EGL/GLES2 headers and original mathematical comparison code. The new verifier is MIT. The output is the generated triangle from the isolated FBO, with no desktop capture. Project NOTICE and PROVENANCE are unchanged. The hash inventory identifies retained research evidence, not a statement licensing or disclosing the private archives.
