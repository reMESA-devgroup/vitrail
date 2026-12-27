/* SPDX-License-Identifier: MIT */
#include "vitrail_texture_state.h"
#include "vitrail_resource_layout.h"
#include <errno.h>
#include <string.h>
static int
valid_span(const void *p, size_t n)
{
   return (!n || p) && n <= UINTPTR_MAX - (uintptr_t)p;
}
static int
overlap(const void *a, size_t na, const void *b, size_t nb)
{
   return na && nb && (uintptr_t)a < (uintptr_t)b + nb &&
          (uintptr_t)b < (uintptr_t)a + na;
}
int
remesa_rect_pot_rgba8_plan(uint32_t width,uint32_t height,uint32_t last,
                           struct remesa_rect_pot_rgba8_plan *out)
{
   if(!out||!width||!height||(width&(width-1u))||(height&(height-1u)))
      return EINVAL;
   if(width>2048u||height>2048u)return ERANGE;
   unsigned lw=0,lh=0;
   for(uint32_t v=width;v>1;v>>=1)lw++;
   for(uint32_t v=height;v>1;v>>=1)lh++;
   unsigned limit=lw>lh?lw:lh;
   if(last>limit||last>=REMESA_POT_RGBA8_LEVELS)return EINVAL;
   struct remesa_rect_pot_rgba8_plan p={
      .width=width,.height=height,.last_level=last};
   for(unsigned l=0;l<=last;l++){
      p.offset[l]=p.bytes;
      p.bytes+=(size_t)width*height*4u;
      if(width>1)width>>=1;
      if(height>1)height>>=1;
   }
   *out=p;return 0;
}
/* Pinned historical producer orders (0,0),(0,1),(1,0),(1,1).
 * Expand the coordinate into even bits. The output uses Y-even, X-odd. */
static uint32_t
morton_spread(uint32_t x)
{
   x = (x | (x << 8)) & 0x00ff00ffu;
   x = (x | (x << 4)) & 0x0f0f0f0fu;
   x = (x | (x << 2)) & 0x33333333u;
   return (x | (x << 1)) & 0x55555555u;
}

int
remesa_rect_pot_rgba8_pack_ordered(const struct remesa_rect_pot_rgba8_plan *plan,
                      const struct remesa_texture_layout *layout,
                      const void *linear, size_t linear_capacity,
                      void *twiddled, size_t twiddled_capacity,
                      enum remesa_rgba8_transfer_order order)
{
   if ((unsigned)order > REMESA_RGBA8_OPAQUE_X ||
       !plan || !layout || !linear || !twiddled)
      return EINVAL;
   struct remesa_rect_pot_rgba8_plan expected;
   int e=remesa_rect_pot_rgba8_plan(plan->width,plan->height,plan->last_level,&expected);
   if(e)return e;
   if(plan->bytes!=expected.bytes||memcmp(plan->offset,expected.offset,sizeof(plan->offset)))
      return EINVAL;
   if (layout->count != plan->last_level + 1u ||
       layout->bytes > linear_capacity)
      return EINVAL;
   if (twiddled_capacity < plan->bytes)
      return ENOSPC;
   if (!valid_span(linear, linear_capacity) ||
       !valid_span(twiddled, twiddled_capacity) ||
       !valid_span(plan, sizeof(*plan)) ||
       !valid_span(layout, sizeof(*layout)) ||
       overlap(linear, linear_capacity, twiddled, twiddled_capacity) ||
       overlap(plan, sizeof(*plan), twiddled, twiddled_capacity) ||
       overlap(layout, sizeof(*layout), twiddled, twiddled_capacity))
      return EINVAL;
   size_t end = 0;
   for (unsigned l = 0; l < layout->count; ++l) {
      const struct remesa_texture_level *m = &layout->levels[l];
      unsigned width=plan->width>>l,height=plan->height>>l;
      if(!width)width=1;
      if(!height)height=1;
      uint64_t span=(uint64_t)m->stride*height;
      if (m->width != width || m->height != height || m->stride < width * 4u ||
          (m->stride & 3u) || m->offset != end || span != m->bytes ||
          m->offset > layout->bytes || span > layout->bytes - m->offset)
         return EINVAL;
      end = m->offset + m->bytes;
   }
   if (end != layout->bytes)
      return EINVAL;
   /* No writes until ALL levels have been validated. Padding and capacity
    * outside the logical packed payload are not included or modified. */
   for (unsigned l = 0; l < layout->count; ++l) {
      const struct remesa_texture_level *m = &layout->levels[l];
      const uint8_t *src = (const uint8_t *)linear + m->offset;
      uint8_t *dst = (uint8_t *)twiddled + plan->offset[l];
      /* Each square along the longer dimension is a separate Morton tile.
       * Once the shorter axis is exhausted, the long-axis bits become
       * contiguous tile indices (original rev121 CPU readback). */
      unsigned side=m->width<m->height?m->width:m->height,mask=side-1u;
      unsigned area=side*side;
      for (unsigned y = 0; y < m->height; ++y) {
         uint32_t yi = morton_spread(y&mask);
         uint32_t ytile=m->height>=m->width?(y/side)*area:0;
         for (unsigned x = 0; x < m->width; ++x) {
            uint32_t i=ytile+(m->width>m->height?(x/side)*area:0)+
                      (yi|(morton_spread(x&mask)<<1));
            const uint8_t *pixel=src+(size_t)y*m->stride+4u*x;
            uint8_t *target=dst+4u*i;
            /* Compose the mathematical channel permutation directly with
             * existing independently observed coordinate order. No second
             * pass over destination bytes, and no new hardware assumption. */
            if (order == REMESA_RGBA8_COPY)
               memcpy(target,pixel,4);
            else {
               const unsigned swap = order == REMESA_RGBA8_R_TO_B;
               target[0]=pixel[2u*swap];
               target[1]=pixel[1];
               target[2]=pixel[2u*(1u-swap)];
               target[3]=order==REMESA_RGBA8_OPAQUE_X?255u:pixel[3];
            }
         }
      }
   }
   return 0;
}

int
remesa_rect_pot_rgba8_pack(const struct remesa_rect_pot_rgba8_plan *plan,
                      const struct remesa_texture_layout *layout,
                      const void *linear,size_t linear_capacity,
                      void *twiddled,size_t twiddled_capacity)
{
   return remesa_rect_pot_rgba8_pack_ordered(plan,layout,linear,linear_capacity,
                  twiddled,twiddled_capacity,REMESA_RGBA8_COPY);
}

