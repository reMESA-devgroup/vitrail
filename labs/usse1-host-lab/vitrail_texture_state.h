/* SPDX-License-Identifier: MIT */
#ifndef REMESA_TEXTURE_STATE_H
#define REMESA_TEXTURE_STATE_H
#include <stdint.h>
#include <stddef.h>
#define REMESA_POT_RGBA8_LEVELS 12u
struct remesa_texture_layout;
struct remesa_rect_pot_rgba8_plan {
   uint32_t width,height,last_level;
   size_t offset[REMESA_POT_RGBA8_LEVELS],bytes;
};
int remesa_rect_pot_rgba8_plan(uint32_t width,uint32_t height,uint32_t last_level,
                               struct remesa_rect_pot_rgba8_plan *);
/* CPU byte-order transform only. This enum describes channel bytes, not
 * SGX texture formats, sampler semantics or GPU admission. */
enum remesa_rgba8_transfer_order {
   REMESA_RGBA8_COPY,
   REMESA_RGBA8_R_TO_B,
   REMESA_RGBA8_OPAQUE_X
};
int remesa_rect_pot_rgba8_pack_ordered(const struct remesa_rect_pot_rgba8_plan *,
   const struct remesa_texture_layout *, const void *, size_t, void *, size_t,
   enum remesa_rgba8_transfer_order);
int remesa_rect_pot_rgba8_pack(const struct remesa_rect_pot_rgba8_plan *,
                               const struct remesa_texture_layout *,
                               const void *linear,size_t linear_capacity,
                               void *twiddled,size_t twiddled_capacity);
#endif
