# Source identities — Beta 1.0 graphics review

The preserved R140 component archive `Vitrail-R140-3D-source-and-integration-PRIVATE.zip` has SHA-256 `c8de6527d82e3507d4a7f1259a977aaaaac8782000c74ebc0b41a28e5be51ae2`. Its exact source bytes were the inputs to this review. The public files are a bounded selection of semantic-only, ownership, metadata and public 2D-field code. The original private archive remains intact. This is not a clean-room certification; the historical provenance and source-specific notices remain unchanged. Hardware instruction/scene encoders with unresolved origin are excluded rather than deleting an attribution. Two 2D files were adapted only to remove historical alternate framing, leaving publicly documented copy/fill field arithmetic.

| Published relative path (from repo root) | Original archive SHA-256 | Treatment |
| --- | --- | --- |
| `vitrail-3D/beta-core/vitrail_shader_ir.h` | `e3ddb5b33e5a3a0fc0a82788f0ebbd8e3df435fe35e6764e593ebbea41c8c038` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_shader_storage.c` | `212c2d98644a30deb0643669a56d2ef084a843958335667e833c62aa0fbd2b22` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_shader_storage.h` | `7aa312870f45f585e180a20280c759a4cde054cbb4ae152966153762238d66c7` | Unchanged original source |
| `vitrail-3D/beta-core/tests/test_shader_storage.c` | `ffd4905ba844746badef9a1b222efbc37bfd02dd5504138d9fe072efe4ddb9b2` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_texture.c` | `8d29eacd3a0dcee2d1464dcab88cf7576617d08b8f37748af60be8353729d43b` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_texture.h` | `8d14b55d6a762cae7558199215b35b7e8e548d85ddb82c9a7da1bfe589c06a3b` | Unchanged original source |
| `vitrail-3D/beta-core/tests/test_texture_contract.c` | `00b947ffc2b8c92be15eb6236fc9425414ef54103ed89b5c9ce02addc4eee52f` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_copytex_plan.h` | `d73769f02df8f5be44288a0ec93350f269d788bbc00c4c6a516c956e3095341c` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_copytex_quad.h` | `eaabd1b560143a1a122c83886938d7040e97bfea68e8498ffc5f9a4cc52af3cb` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_cube_atlas.h` | `29d64e27653f492ce08e7e50768969d4317c4b3db5a372b28b72903105792ab1` | Unchanged original source |
| `vitrail-3D/beta-core/tests/test_r95_cube_atlas.c` | `447fa3d67f437a9f31105c90bc38e4eefc00e15a86909fe32f97ef05967c48fe` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_gl_framebuffer_rect.h` | `0035d72b3e4bba12dabd48c90d3b1a640cfe8ec653a14c22c00b44cd8cca1603` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_color_clear_contract.h` | `80fd7f424b3bc8665ec226fd7159fc53f18a2b4aacf39419436546e3915d3470` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_hre_index.h` | `55b4e9af1683c103f32b460ddfa9e32aa7704aa1f7cd1fce90eaf029b3a922c3` | Unchanged original source |
| `vitrail-3D/beta-core/resource.c` | `d93278edf43d29093542c2a359b09ad0c2b1fde4b568ba84c67191e80638406a` | Unchanged original source |
| `vitrail-3D/beta-core/draw_packet.c` | `c3385d3df6389645cc8fcaf14963baed333fd56a2182d8ed25fb5a5484dbae41` | Unchanged original source |
| `vitrail-3D/beta-core/include/remesa/resource.h` | `da81bd7daea847881a13756bcfc3cdcd6bc57f479cdd246edf0fc1f5e9cd9df8` | Unchanged original source |
| `vitrail-3D/beta-core/include/remesa/draw_packet.h` | `43a0b4f00fe92a2a5da7c5dafd011419483174c7c81edcbbb972d3dd4e224c33` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_render_pass.c` | `02d6e7266f33ff2ac044608e2195cc378521e120db0ecfabf32256a0fd2b3e39` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_render_pass.h` | `1791b62c0c9c8f04908117583e9b8a62dc45a1e28946bbbb267fdb5caa98e6ed` | Unchanged original source |
| `vitrail-3D/beta-core/tests/test_render_pass.c` | `fcae16135d9bb7f4259d94d9519e552e6d280fb0281735e1f18ad01b851c660b` | Unchanged original source |
| `vitrail-2d/beta-core/vitrail_twod.c` | `27e30c337b8f56326b88b32d133ca277b60a8a301db5a65cb0c9cde41389bc3e` | Removed historical alternate stream framing; public copy and fill arithmetic unchanged. |
| `vitrail-2d/beta-core/vitrail_twod.h` | `dad491fddd80b603bac39d9d9a565a309c58f8ca1ed8c75c879490f1a82673e1` | Removed alternate framing declarations and build gate; retained public copy/fill contracts. |
| `vitrail-2d/beta-core/vitrail_copy.h` | `2c4d2ded749c602daf49875a6760a780ec4ea672036cd4fbc7bb87fe64f29ceb` | Unchanged original source |
| `vitrail-2d/beta-core/tests/test_twod_fill.c` | `99b02c848741d06ed68a333372a1f7b5eb4aa2d01f2fd7e3c44e9c0e4638f116` | Unchanged original source |
| `vitrail-2d/beta-core/include/remesa/twod_copy_uapi.h` | `c9c418c6913916db9aadb0a226234df1f8ff5c8c41c4ee8957e533258078f06b` | Unchanged original source |
| `vitrail-2d/beta-core/include/remesa/twod_fill_uapi.h` | `3c761ebe00f620eda8219a306e0505719e3fdc81f2d07a7572f17d6f80277e3d` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_sampler_state.c` | `211612f5d793b81d989226a60d9ad902059a768a6ade8486f1514fff94a292af` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_sampler_state.h` | `258351a4b391a6645986103a61856bc32310d459a21584297a7bf434bfea9141` | Unchanged original source |
| `vitrail-3D/beta-core/tests/test_sampler_state.c` | `4ed03f60786e3f88b5f92925aff1d1552cc06a9ca213e633cadef48a247dbcc7` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_texture_binding.c` | `620165f6518c480c31299b1b3f2db989ed4585c339a4e308a188716d166b7d1f` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_texture_binding.h` | `90b28ec39a3b088d048974fe3eb1d52e1865b96edfbad2df2f597e3a17d7d6ba` | Unchanged original source |
| `vitrail-3D/beta-core/vitrail_resource_ref.h` | `66a2184d6830bfae859eb98092dfd8268f47632cab105b51d467e2402b8daaa1` | Unchanged original source |
| `vitrail-3D/beta-core/tests/test_texture_binding.c` | `b7956c6ebef4bdf015c30584f7091332894b5d3e1f1062f61bca6a6f776cbc82` | Unchanged original source |

The new copy fixture, build scripts and technical documents are original additions. New test: public PSB register fields independently cross-checked against the pinned Linux GMA500 header identified in the 2D datasheet. Historical vendor-oracle-only fixtures are excluded. No private data, raw hardware traces, binary or firmware is included. Source notices and MIT license apply as recorded in the original files.
