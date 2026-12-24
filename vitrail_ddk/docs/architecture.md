# Architecture and data flow

```mermaid
flowchart TD
 App[OpenGL / GLES application] --> Front[Mesa GLX / EGL / GLES frontend]
 Front --> NIR[State tracker and NIR]
 NIR --> Gallium[Vitrail Gallium screen/context]
 Gallium --> Compile[Native VS/FS lowering and linking]
 Gallium --> Resources[Resources and fixed state]
 Compile --> Plan[PDS transport and typed scene plan]
 Resources --> Plan
 Plan --> K[Paired DRM UAPI and validator]
 K --> Mem[File-owned BOs / MMU]
 K --> HW[SGX scene: TA / ISP / PBE]
 HW --> Target[Retired color/depth BO]
 Target --> Sync[Retirement/fence/publication]
 Target --> Copy[Native 2D copy]
 Copy --> Sync
 Sync --> Display[Xorg DRI3 / Present / display]
```

This is the software architecture, not an official hardware block diagram. The public-facing API state becomes a Gallium request, then typed shader/scene resources. Kernel-side validation independently checks ownership and admitted structures. SGX executes a scene; only actual retirement plus pixel evidence and correct consumer publication count as a completed visible render.

| Source area (inside tree/src/gallium/drivers/vitrail) | Responsibility |
|---|---|
| vitrail_screen.c | Gallium callbacks; framebuffer state, resource admission, draw/clear/blit/publication |
| vitrail_draw.c, draw_packet.c, vitrail_native_draw_plan.c | typed draw planning |
| vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c | compiler and native linkage |
| vitrail_pds.c, vitrail_pds_structure.c, vitrail_native_static_pds.c | dispatch and data transport |
| vitrail_ta_scene.c, vitrail_ta_index.c, vitrail_depth_scene_image.c | scene and attachment planning |
| vitrail_linux.c, vitrail_linux_memory.c, vitrail_retained_transport.c, vitrail_persistent.c, resource.c | kernel transport and object state |
| vitrail_dri.c, vitrail_x11_loader.c, vitrail_present.c, vitrail_drm_display.c, vitrail_twod.c | display and copy |
| meson.build | static vitrail_loader library; linked into Mesa DRI target |

The paired kernel module is remesa_gma500gfx. Kernel/Kbuild and psb_drv.c define the module and ioctl registration. The internal kernel currently also builds separate video code, so a release advertised as 3D-only needs an actual source/build split and audit.

Keep FIRE #3 and the qualified raster reference unchanged while isolating new stages. Command metadata, shader execution, target write, retirement and final presentation are distinct observations. Legacy CPU helpers exist in the source tree but must not be counted as native hardware rendering.
