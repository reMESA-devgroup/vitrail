/* SPDX-License-Identifier: MIT
 * Public psb_reg.h block types, fields and ROP arithmetic; no GPU access. */
#include "vitrail_twod.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
static uint32_t word(const unsigned char *p)
{
   return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
int main(void)
{
   struct remesa_twod_copy r = {
      .source = {1, 0x41000000, 4096, 32, 32, 128, REMESA_TWOD_ARGB8888},
      .destination = {2, 0x42000000, 4096, 32, 32, 128, REMESA_TWOD_ARGB8888},
      .request_base=0x40000000,.width=7,.height=9
   };
   unsigned cases=0;
   for (unsigned same=0;same<2;same++){
      if(same)r.destination=r.source;
      for(unsigned sx=0;sx<24;sx+=3)for(unsigned sy=0;sy<24;sy+=3)
      for(unsigned dx=0;dx<24;dx+=3)for(unsigned dy=0;dy<24;dy+=3){
         r.source_x=sx;r.source_y=sy;r.destination_x=dx;r.destination_y=dy;
         struct remesa_twod_copy_plan p;
         assert(!remesa_twod_copy_prepare(&r,&p));
         const unsigned revx=sx<dx,revy=sy<dy;
         const unsigned order=revx?(revy?1:2):(revy?3:0);
         assert(p.dwords==10 && p.source_id==r.source.allocation_id && p.destination_id==r.destination.allocation_id);
         assert(word(p.command)==0x70000000 && word(p.command+4)==(0xa0060000|128));
         assert(word(p.command+8)==r.destination.gpu_address-r.request_base);
         assert(word(p.command+12)==(0x90060000|128));
         assert(word(p.command+16)==r.source.gpu_address-r.request_base);
         assert(word(p.command+20)==(0x30000000|((sx+revx*6)<<12)|(sy+revy*8)));
         assert(word(p.command+24)==(0x8001cccc|(order<<23)));
         assert(word(p.command+28)==(((dx+revx*6)<<12)|(dy+revy*8)));
         assert(word(p.command+32)==((7<<12)|9)&&word(p.command+36)==0xf0000000);
         assert(p.source_first==r.source.gpu_address+sy*128+sx*4);
         assert(p.source_end==p.source_first+8*128+7*4);
         assert(p.destination_first==r.destination.gpu_address+dy*128+dx*4);
         assert(p.destination_end==p.destination_first+8*128+7*4);
         cases++;
      }
   }
   struct remesa_twod_copy_plan p,old;
   memset(&p,0xac,sizeof p);old=p;
   r.width=8;assert(remesa_twod_copy_prepare(&r,&p)==EOPNOTSUPP&&!memcmp(&p,&old,sizeof p));
   r.width=7;r.destination.gpu_address+=4;
   assert(remesa_twod_copy_prepare(&r,&p)==EINVAL&&!memcmp(&p,&old,sizeof p));
   printf("PASS %u public-field copy packets and transactional refusal; GPU0\n",cases);
}
