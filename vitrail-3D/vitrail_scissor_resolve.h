/* SPDX-License-Identifier: MIT
 * A scissor is a half-open rectangle in framebuffer storage coordinates.
 * R131 physical evidence rejected viewport rebasing as a clipping method.
 * R132 preserves actual shader/viewport and resolves only intersecting pixels.
 */
#ifndef VITRAIL_SCISSOR_RESOLVE_H
#define VITRAIL_SCISSOR_RESOLVE_H
#include "vitrail_gl_framebuffer_rect.h"
#include <errno.h>
#include <stdbool.h>
struct rn_scissor_resolve_plan {
   struct vitrail_gl_rect rect;
   bool empty, full;
};
static inline int
rn_scissor_resolve_plan_build(unsigned w,unsigned h,const struct vitrail_gl_rect *r,
                              struct rn_scissor_resolve_plan *out)
{
   if(!w||!h||w>=2048||h>=2048||!r||!out||r->x0>r->x1||r->y0>r->y1)return EINVAL;
   struct vitrail_gl_rect clipped={r->x0>w?w:r->x0,r->y0>h?h:r->y0,
                                   r->x1>w?w:r->x1,r->y1>h?h:r->y1};
   *out=(struct rn_scissor_resolve_plan){.rect=clipped,
      .empty=clipped.x0==clipped.x1||clipped.y0==clipped.y1,
      .full=!clipped.x0&&!clipped.y0&&clipped.x1==w&&clipped.y1==h};
   return 0;
}
#endif
