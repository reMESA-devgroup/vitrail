/* SPDX-License-Identifier: MIT */
/* Independent host oracle: recursively visit square quadrants in Y-first
 * coordinate order, from stated reMESA tile convention. Not a GPU proof. */
#include "../vitrail_texture_state.h"
#include "../vitrail_resource_layout.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void pixel(unsigned char **out,const unsigned char *in,unsigned order)
{
   unsigned char channels[4];
   if(order==REMESA_RGBA8_R_TO_B){
      channels[0]=in[2];channels[1]=in[1];channels[2]=in[0];channels[3]=in[3];
   }else{
      memcpy(channels,in,4);
      if(order==REMESA_RGBA8_OPAQUE_X)channels[3]=255;
   }
   memcpy(*out,channels,4);*out+=4;
}
static void square(unsigned char **out,const unsigned char *src,unsigned stride,
                   unsigned x,unsigned y,unsigned side,unsigned order)
{
   if(side==1){pixel(out,src+(size_t)y*stride+x*4u,order);return;}
   unsigned h=side/2;
   square(out,src,stride,x,y,h,order);
   square(out,src,stride,x,y+h,h,order);
   square(out,src,stride,x+h,y,h,order);
   square(out,src,stride,x+h,y+h,h,order);
}
int main(void)
{
   unsigned n=0,negative=0;
   for(unsigned lw=0;lw<=7;lw++)for(unsigned lh=0;lh<=7;lh++)
   for(unsigned order=0;order<3;order++)for(unsigned last=0;last<=(lw>lh?lw:lh);last++){
      unsigned w=1u<<lw,h=1u<<lh;
      struct remesa_rect_pot_rgba8_plan plan;
      struct remesa_texture_layout layout={.count=last+1};
      assert(!remesa_rect_pot_rgba8_plan(w,h,last,&plan));
      size_t occupied=0;
      for(unsigned l=0;l<=last;l++){
         unsigned ww=w>>l,hh=h>>l;
         if(!ww)ww=1;
         if(!hh)hh=1;
         unsigned stride=ww*4+12;
         layout.levels[l]=(struct remesa_texture_level){ww,hh,stride,layout.bytes,(size_t)stride*hh};
         layout.bytes+=(size_t)stride*hh;
         assert(plan.offset[l]==occupied);occupied+=(size_t)ww*hh*4u;
      }
      assert(plan.bytes==occupied);
      size_t outsize=occupied+37;
      unsigned char *linear=malloc(layout.bytes),*before=malloc(layout.bytes);
      unsigned char *out=malloc(outsize),*oracle=malloc(outsize),*cur=oracle;
      assert(linear&&before&&out&&oracle);
      for(size_t i=0;i<layout.bytes;i++)linear[i]=(i*19+i/7+order*53)&255;
      memcpy(before,linear,layout.bytes);memset(out,0xcf,outsize);memset(oracle,0xcf,outsize);
      for(unsigned l=0;l<=last;l++){
         const struct remesa_texture_level *m=&layout.levels[l];
         unsigned side=m->width<m->height?m->width:m->height;
         for(unsigned y=0;y<m->height;y+=side)for(unsigned x=0;x<m->width;x+=side)
            square(&cur,linear+m->offset,m->stride,x,y,side,order);
      }
      assert((size_t)(cur-oracle)==occupied);
      assert(!remesa_rect_pot_rgba8_pack_ordered(&plan,&layout,linear,layout.bytes,out,outsize,order));
      assert(!memcmp(out,oracle,outsize));assert(!memcmp(linear,before,layout.bytes));
      if(order==REMESA_RGBA8_COPY){
         memset(out,0xcf,outsize);assert(!remesa_rect_pot_rgba8_pack(&plan,&layout,linear,layout.bytes,out,outsize));
         assert(!memcmp(out,oracle,outsize));
      }
      memset(out,0x7a,outsize);
      assert(remesa_rect_pot_rgba8_pack_ordered(&plan,&layout,linear,layout.bytes,out,outsize,99)==EINVAL);
      assert(remesa_rect_pot_rgba8_pack_ordered(&plan,&layout,linear,layout.bytes,out,occupied-1,order)==ENOSPC);
      layout.levels[last].offset++;
      assert(remesa_rect_pot_rgba8_pack_ordered(&plan,&layout,linear,layout.bytes,out,outsize,order)==EINVAL);
      layout.levels[last].offset--;
      assert(remesa_rect_pot_rgba8_pack_ordered(&plan,&layout,linear,layout.bytes,linear,layout.bytes,order)==EINVAL);
      plan.offset[last]++;
      assert(remesa_rect_pot_rgba8_pack_ordered(&plan,&layout,linear,layout.bytes,out,outsize,order)==EINVAL);
      for(size_t i=0;i<outsize;i++)assert(out[i]==0x7a);
      assert(!memcmp(linear,before,layout.bytes));negative+=5;n++;
      free(linear);free(before);free(out);free(oracle);
   }
   printf("PASS %u independently computed POT chains (three byte orders, partial/full, padded input), %u transactional rejections; CPU ONLY\n",n,negative);
   return 0;
}
