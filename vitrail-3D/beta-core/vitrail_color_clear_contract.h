/* SPDX-License-Identifier: MIT */
#ifndef VITRAIL_COLOR_CLEAR_CONTRACT_H
#define VITRAIL_COLOR_CLEAR_CONTRACT_H

#include "vitrail_gl_framebuffer_rect.h"

/* Internal plan/receipt contract. Neither structure is a UAPI. Build the
 * lease snapshot only from a trusted live allocator and the receipt only
 * from the scoped submit backend. A userspace object ID cannot by itself
 * prove byte non-aliasing or authenticate a completion. */
struct vitrail_clear_color_lease {
   uint64_t owner, resource, generation, reservation;
   uint64_t storage_bytes;
   uint32_t width, height, stride;
   bool writer_held, cpu_mapped, external_writer;
   bool depth_disjoint; /* no API depth attachment, or verified disjoint */
};

struct vitrail_clear_color_plan {
   uint64_t owner, resource, generation, reservation;
   uint64_t write_end;
   uint32_t width, height, stride, pixel;
};

enum vitrail_clear_color_admission {
   VITRAIL_CLEAR_COLOR_REFUSED,
   VITRAIL_CLEAR_COLOR_EMPTY,
   VITRAIL_CLEAR_COLOR_READY,
};

static inline enum vitrail_clear_color_admission
vitrail_clear_color_prepare(const struct vitrail_clear_color_lease *lease,
                            const struct vitrail_gl_rect *rect, uint32_t pixel,
                            struct vitrail_clear_color_plan *out)
{
   struct vitrail_gl_rect clipped;
   if (!lease || !out)
      return VITRAIL_CLEAR_COLOR_REFUSED;
   enum vitrail_gl_coverage coverage =
      vitrail_gl_framebuffer_rect(lease->width, lease->height, rect, &clipped);
   if (coverage == VITRAIL_GL_RECT_EMPTY)
      return VITRAIL_CLEAR_COLOR_EMPTY;
   if (coverage != VITRAIL_GL_RECT_FULL ||
       !lease->owner || !lease->resource || !lease->generation ||
       !lease->reservation || !lease->writer_held ||
       lease->cpu_mapped || lease->external_writer || !lease->depth_disjoint)
      return VITRAIL_CLEAR_COLOR_REFUSED;
   uint64_t row = (uint64_t)lease->width * 4;
   if (row > lease->stride || (lease->stride & 3))
      return VITRAIL_CLEAR_COLOR_REFUSED;
   /* row <= stride, both dimensions and stride <= UINT32_MAX. */
   uint64_t end = (uint64_t)(lease->height - 1) * lease->stride + row;
   if (end > lease->storage_bytes)
      return VITRAIL_CLEAR_COLOR_REFUSED;
   *out = (struct vitrail_clear_color_plan){
      .owner = lease->owner, .resource = lease->resource,
      .generation = lease->generation, .reservation = lease->reservation,
      .write_end = end, .width = lease->width, .height = lease->height,
      .stride = lease->stride, .pixel = pixel,
   };
   return VITRAIL_CLEAR_COLOR_READY;
}

enum vitrail_clear_color_progress {
   VITRAIL_CLEAR_COLOR_CANCEL,  /* proven not issued */
   VITRAIL_CLEAR_COLOR_RETAIN,  /* pending, failed, or ambiguous */
   VITRAIL_CLEAR_COLOR_PUBLISH, /* exact job retired and fence signalled */
};

struct vitrail_clear_color_receipt {
   uint64_t owner, resource, generation, reservation, fence;
   bool issued, not_issued, retired, signalled, success;
};

static inline enum vitrail_clear_color_progress
vitrail_clear_color_finish(const struct vitrail_clear_color_plan *plan,
                           const struct vitrail_clear_color_receipt *receipt,
                           uint64_t installed_fence)
{
   if (!plan || !receipt || !plan->owner || !plan->resource ||
       !plan->generation || !plan->reservation || !plan->write_end ||
       plan->owner != receipt->owner ||
       plan->resource != receipt->resource ||
       plan->generation != receipt->generation ||
       plan->reservation != receipt->reservation)
      return VITRAIL_CLEAR_COLOR_RETAIN;
   if (receipt->not_issued && !receipt->issued && !receipt->retired &&
       !receipt->signalled && !receipt->success && !receipt->fence && !installed_fence)
      return VITRAIL_CLEAR_COLOR_CANCEL;
   if (receipt->issued && !receipt->not_issued && receipt->retired &&
       receipt->signalled && receipt->success && installed_fence && receipt->fence == installed_fence)
      return VITRAIL_CLEAR_COLOR_PUBLISH;
   return VITRAIL_CLEAR_COLOR_RETAIN;
}
#endif
