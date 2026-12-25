# Hardware and qualification matrix

| Item | Baseline |
|---|---|
| Primary physical device | Dell Inspiron Mini 12/1210, Intel Atom Z520, GMA 500/Poulsbo |
| GPU | PowerVR SGX535 rev121, observed CORE_ID 0x01130000 and CORE_REV 0x00010201 |
| Userspace | 32-bit x86, Mesa 25.2.0-derived tree |
| Test kernel | 5.10.240-antix.1-486-smp, isolated candidate, stock recovery preserved |
| Tester | 6.1.0-53-686-pae, Debian 6.1.187-1, build and symbol verification only |

Other SGX revisions, platforms and PCI IDs are separate targets. Do not assume a binary stream or register setting is portable.

## Qualified physical results

| Revision | Evidence |
|---|---|
| R114 | Local HTML/CSS/Canvas 2D page visibly rendered with native scene receipts |
| R117/R127 | Basic WebGL 1.0, 496 expected red pixels on real Xorg window and desktop, default framebuffer-discard path |
| R118b | Private → shared color copy, 4,096 pixels correct; 2D GPU copy rather than zero-copy |
| R119/R120/R123 | Partial color and typed depth/stencil copies, Z24X8 and packed Z24S8 masks |
| R124/R125 | Private ANGLE API tests, format precision fixtures RGBA4, RGB5_A1, RGB565 for tested representations |
| R130 | SA16/PA1 scalar uniform class, 8 scenes, 909,312 pixel comparisons within ±1 channel, no CPU rendering or copy |
| R131 | Negative: viewport reparameterization touched 1,049 exterior pixels; discarded |
| R132 | Eight cropped draws; 32,768 compared pixels, 16 native 2D copies and zero CPU copies; empty rectangle rejected |
| R133 | 589,824 compared pixels, 20 native scenes including references, 20 GPU copies, no CPU copies. Variable-W, partial geometry, 1px, empty and gate-off negatives passed |

## Pending

Full OpenGL 2.1/GLES2 conformance, WebKit preserved framebuffer path, application usability (WhatsApp access refusal and unresolved texture-memory qualification; Discord blank login shell despite real GPU receipts; Telegram pending), actual gameplay in OpenArena/Minecraft, measured representative FPS, native Wayland, Vulkan, suspend/hibernate, general DKMS installation and kernel update/recovery remain open. A menu, a renderer string or a successful unit test is not a gameplay, GPU or conformance certificate.

## Snapshot identity

R133 full reconstructed archive: 28,260 members, SHA-256 10ec695e4002961490800efe7889ab24e60a1a134f1e3ec802ed01345ae27cbb. Runtime libgallium SHA-256 9fd7bc56103fb6a708f3bc2233f817a12a929721efbe0ee2ef886c93fb96fe6d. Physical module SHA-256 55572e7bd550e2d9c73e04bbb8805186ef79cf9af3c08064100e3a3b15b7f114, Build ID fa14360c0b3d672d8882835565336d84b9a0f954. R133 raw physical archive SHA-256 a3c22ed174468772eb15824c940115c0d61fe6629aa3a83173df4bb8325acfa2.

The archive source and compiled runtime are separate artifacts; verify both. The numbers describe the stated fixtures, not all API states.


## R134–R135 addendum (23 December 2026)

Complex gradients and scissor/2D resolve passed separate physical fixtures: 917,504 pixels checked per revision, ten native scene submissions and eight 2D copies, no CPU copy. This does not establish full WhatsApp UI or conformance. R135 corrected register pressure without increasing limits; a separate two-group PA7 coverage shader remained the next composition obstacle. R136 subsequently passed a physical fixture for two groups of varyings, square root, blending and scissor, with over 900,000 compared pixels and no CPU copies. The validated historical WebGL scene does not establish the complete preserved WebKit framebuffer path.

Vertex texture fetch is a roadmap item: at least one GLES2 vertex-stage texture sampler, only after a physical test executes vertex sampling and verifies geometry/pixels without software fallback. Current source gates reject vertex texture use; do not advertise a nonzero vertex sampler count before qualification. DKMS compatibility should select tested kernel API adaptations at compile time instead of replacing a distribution kernel; the exact R138 6.1 PAE candidate compiled, with 304 matching imported symbol CRCs and the expected vermagic, but target physical validation is incomplete.

## R138 qualification update

- R138's paired i386 X11/Wayland runtime loaded on the Mini; WebGL 1.0 rendered with seven native retirements and 496 exact expected pixels, without software rendering.
- The texture-residency pressure path passed a real Gallium fixture in i386/QEMU; it was not exercised in that physical WebGL control. The WhatsApp trial reached 16 native scenes but encountered EACCES on a repeated typed copy after the buffer was used as a texture. No application usability or physical pressure-path qualification is claimed.
- R139 diagnostic instrumentation is under investigation; it is not a qualified fix.

## R140 qualification update

R139 isolated the repeated access refusal after a render target was sampled and reused. R140 retires the internal idle cached CPU view while preserving backing, ownership, lease and MMU checks. It passed the same SGX535 fixture: 528,384 exact pixel comparisons, three native scenes, four GPU 2D copies, zero CPU copies and an explicit kernel reclamation receipt. The R140 default WebGL control also passed (496 expected pixels, seven native submissions). The 6.1.0-53-686-pae module was rebuilt with 304 matching symbol CRCs; VAIO P physical qualification is still pending. See [R140 selected source and tests](https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/vitrail-krn/review/r140/README.md). Application usability remains a separate test.
