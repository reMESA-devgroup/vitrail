/* SPDX-License-Identifier: MIT */
#ifndef VITRAIL_GL_FRAMEBUFFER_RECT_H
#define VITRAIL_GL_FRAMEBUFFER_RECT_H

#include <stdbool.h>
#include <stdint.h>

/* Gallium hands the driver unsigned, half-open framebuffer coordinates.
 * Keep this API-space operation separate from the hardware viewport, Y
 * orientation, and packing of TA/ISP state. */
struct vitrail_gl_rect {
   uint32_t x0, y0, x1, y1;
};

enum vitrail_gl_coverage {
   VITRAIL_GL_RECT_INVALID,
   VITRAIL_GL_RECT_EMPTY,
   VITRAIL_GL_RECT_PARTIAL,
   VITRAIL_GL_RECT_FULL,
};

static inline enum vitrail_gl_coverage
vitrail_gl_framebuffer_rect(uint32_t width, uint32_t height,
                           const struct vitrail_gl_rect *in,
                           struct vitrail_gl_rect *out)
{
   if (!width || !height || !out ||
       (in && (in->x1 < in->x0 || in->y1 < in->y0)))
      return VITRAIL_GL_RECT_INVALID;

   struct vitrail_gl_rect r = {0, 0, width, height};
   if (in) {
      r.x0 = in->x0 < width ? in->x0 : width;
      r.y0 = in->y0 < height ? in->y0 : height;
      r.x1 = in->x1 < width ? in->x1 : width;
      r.y1 = in->y1 < height ? in->y1 : height;
   }
   *out = r;
   if (r.x0 == r.x1 || r.y0 == r.y1)
      return VITRAIL_GL_RECT_EMPTY;
   if (!r.x0 && !r.y0 && r.x1 == width && r.y1 == height)
      return VITRAIL_GL_RECT_FULL;
   return VITRAIL_GL_RECT_PARTIAL;
}
/* Deferred CSO scissor may be treated as unscissored ONLY when the
 * current color/depth extent and live rectangle prove all samples included.
 * No partial-scissor support or hardware register encoding is inferred. */
static inline bool
vitrail_gl_scissor_redundant(bool enabled, bool deferred,
                            bool native_required, bool cpu_geometry,
                            unsigned static_mode, bool set, bool invalid,
                            uint32_t cw, uint32_t ch,
                            uint32_t zw, uint32_t zh,
                            const struct vitrail_gl_rect *rect)
{
   if (!enabled)
      return true;
   if (!deferred || !native_required || cpu_geometry || static_mode != 4 ||
       !set || invalid || !rect || cw != zw || ch != zh)
      return false;
   struct vitrail_gl_rect clipped;
   return vitrail_gl_framebuffer_rect(cw, ch, rect, &clipped) ==
          VITRAIL_GL_RECT_FULL;
}
#endif
