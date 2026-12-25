/* SPDX-License-Identifier: MIT */
#ifndef VITRAIL_COPYTEX_PLAN_H
#define VITRAIL_COPYTEX_PLAN_H
#include <stdbool.h>
#include <stdint.h>
#include <errno.h>

enum vitrail_copy_format { VITRAIL_BGRX8, VITRAIL_BGRA8 };
struct vitrail_copy_level {
   uint64_t object, offset, bytes;
   uint32_t width, height, pitch;
   enum vitrail_copy_format format;
};
struct vitrail_copy_box { int32_t x, y, width, height; };
struct vitrail_copytex_plan {
   /* Half-open destination edges. Source edges keep signed orientation;
    * interpolate between y0 and y1 at pixel centers with nearest filtering. */
   uint32_t dst_x0, dst_x1, dst_y0, dst_y1;
   uint32_t src_x0, src_x1, src_y0, src_y1;
   bool opaque_alpha, preserve_destination;
};
static inline bool
vitrail_copy_level_valid(const struct vitrail_copy_level *l)
{
   if (!l->object || !l->width || !l->height ||
       (l->format != VITRAIL_BGRX8 && l->format != VITRAIL_BGRA8) ||
       (l->pitch & 3) || (l->offset & 3) ||
       (uint64_t)l->width * 4u > l->pitch || l->offset > l->bytes)
      return false;
   const uint64_t span = (uint64_t)(l->height - 1u) * l->pitch +
                         (uint64_t)l->width * 4u;
   return span <= l->bytes - l->offset;
}

/* Model an exact non-scaling texture copy. Identity comes from the verified
 * storage object, not a pointer or GL name. The executor must obtain BOs from
 * its own DRM file, wait the source ingest/retirement fence, forbid feedback,
 * hold both refs through the new fence and preserve partial destinations. */
static inline int
vitrail_copytex_plan(const struct vitrail_copy_level *source,
                      const struct vitrail_copy_level *destination,
                      const struct vitrail_copy_box *s,
                      const struct vitrail_copy_box *d,
                      struct vitrail_copytex_plan *out)
{
   if (!source || !destination || !s || !d || !out ||
       !vitrail_copy_level_valid(source) ||
       !vitrail_copy_level_valid(destination))
      return EINVAL;
   if (source->object == destination->object)
      return EOPNOTSUPP;
   const int64_t h=s->height;
   if (s->width <= 0 || d->height <= 0 || d->width != s->width ||
       (h != d->height && h != -(int64_t)d->height))
      return EOPNOTSUPP;
   const int64_t sx1=(int64_t)s->x+s->width, sy1=(int64_t)s->y+h;
   const int64_t dx1=(int64_t)d->x+d->width, dy1=(int64_t)d->y+d->height;
   if (s->x<0 || s->y<0 || d->x<0 || d->y<0 ||
       sy1 < 0 || sx1 > source->width || sy1 > source->height ||
       (uint32_t)s->y > source->height ||
       dx1 > destination->width || dy1 > destination->height)
      return ERANGE;
   *out=(struct vitrail_copytex_plan) {
      .dst_x0=d->x,.dst_x1=dx1,.dst_y0=d->y,.dst_y1=dy1,
      .src_x0=s->x,.src_x1=sx1,.src_y0=s->y,.src_y1=sy1,
      .opaque_alpha=source->format==VITRAIL_BGRX8 &&
                    destination->format==VITRAIL_BGRA8,
      .preserve_destination=d->x || d->y || dx1!=destination->width ||
                            dy1!=destination->height,
   };
   return 0;
}
#endif
