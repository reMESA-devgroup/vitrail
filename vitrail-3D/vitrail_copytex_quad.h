/* SPDX-License-Identifier: MIT */
#ifndef VITRAIL_COPYTEX_QUAD_H
#define VITRAIL_COPYTEX_QUAD_H
#include "vitrail_copytex_plan.h"

struct vitrail_copy_vertex {
   float x, y, z, w, u, v;
};

/* The retained copy shader gets original image coordinates via a single
 * 2-component perspective varying. This is geometry setup for rasterizing
 * the copy on SGX, not CPU color conversion or CPU pixel copying. */
static inline int
vitrail_copytex_quad(const struct vitrail_copytex_plan *g,
                    const struct vitrail_copy_level *source,
                    const struct vitrail_copy_level *destination,
                    struct vitrail_copy_vertex out[6])
{
   if (!g || !source || !destination || !out ||
       !vitrail_copy_level_valid(source) || !vitrail_copy_level_valid(destination) ||
       source->object==destination->object ||
       source->width>4096 || source->height>4096 ||
       destination->width>4096 || destination->height>4096)
      return EINVAL;
   if (g->src_x0 >= g->src_x1 || g->dst_x0 >= g->dst_x1 ||
       g->dst_y0 >= g->dst_y1 || g->src_y0 == g->src_y1 ||
       g->src_x1>source->width || g->src_y0>source->height ||
       g->src_y1>source->height || g->dst_x1>destination->width ||
       g->dst_y1>destination->height)
      return ERANGE;
   const uint32_t h=g->src_y1>g->src_y0 ? g->src_y1-g->src_y0 : g->src_y0-g->src_y1;
   if (g->dst_x1-g->dst_x0!=g->src_x1-g->src_x0 ||
       g->dst_y1-g->dst_y0!=h)
      return EOPNOTSUPP;
   const float x[2]={
      (float)(2.0*g->dst_x0/destination->width-1),
      (float)(2.0*g->dst_x1/destination->width-1),
   }, y[2]={
      (float)(1-2.0*g->dst_y0/destination->height),
      (float)(1-2.0*g->dst_y1/destination->height),
   }, u[2]={
      (float)((double)g->src_x0/source->width),
      (float)((double)g->src_x1/source->width),
   }, v[2]={
      (float)((double)g->src_y0/source->height),
      (float)((double)g->src_y1/source->height),
   };
   static const unsigned q[6]={0,1,2,2,1,3};
   for (unsigned i=0;i<6;i++) {
      const unsigned k=q[i]&1, j=q[i]>>1;
      out[i]=(struct vitrail_copy_vertex){x[k],y[j],0,1,u[k],v[j]};
   }
   return 0;
}
#endif
