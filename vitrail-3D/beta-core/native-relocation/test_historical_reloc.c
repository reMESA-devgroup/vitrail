/* SPDX-License-Identifier: GPL-2.0-only */
#include "vitrail_historical_reloc.h"
#include <assert.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
   uint32_t v=0;
   struct vitrail_reloc_range p={0x20000000u,0x20000000u};
   unsigned long checks=0;
   for (uint32_t i=0;i<0x20000000u;i+=4096) {
      assert(!vitrail_historical_pds_relative(p,i,1,&v) && v==i);
      ++checks;
   }
   assert(!vitrail_historical_pds_relative(p,p.bytes-1,1,&v) && v==p.bytes-1);
   v=0xdeadbeefu;
   assert(vitrail_historical_pds_relative(p,p.bytes,1,&v)==EINVAL && v==0xdeadbeefu);
   assert(vitrail_historical_pds_relative(p,p.bytes-1,2,&v)==EINVAL && v==0xdeadbeefu);
   struct vitrail_reloc_range low={0x1ffff000u,8192};
   assert(vitrail_historical_pds_relative(low,0,1,&v)==ERANGE && v==0xdeadbeefu);
   assert(!vitrail_historical_pds_relative(low,4096,1,&v) && v==0);
   struct vitrail_reloc_range high={0x3ffff000u,8192};
   assert(vitrail_historical_pds_relative(high,4095,2,&v)==ERANGE && v==0);
   struct vitrail_reloc_range wrap={UINT32_MAX,2};
   assert(vitrail_historical_pds_relative(wrap,0,1,&v)==ERANGE && v==0);
   assert(vitrail_historical_pds_relative(p,0,0,&v)==EINVAL && v==0);
   puts("PDS boundaries PASS");

   struct vitrail_use_window w={0xdeadbeefu,0xcafebabeu};
   struct vitrail_reloc_range u={0x20000000u,0x100000};
   unsigned use_checks=0;
   for (uint32_t i=0;i<0x100000u;i+=16) {
      for (unsigned dm=0;dm<2;dm++) {
         int e=vitrail_historical_use_window(u,i,8,(enum vitrail_reloc_master)dm,&w);
         assert(!e && w.base==(0x20000000u+(i&~0x7ffffu)) && w.offset==(i&0x7ffffu));
         ++use_checks;
      }
   }
   w=(struct vitrail_use_window){0xdeadbeefu,0xcafebabeu};
   assert(vitrail_historical_use_window(u,0,1,(enum vitrail_reloc_master)3,&w)==EPERM);
   assert(w.base==0xdeadbeefu && w.offset==0xcafebabeu);
   assert(vitrail_historical_use_window(u,0x7fff8,8,VITRAIL_RELOC_VERTEX,&w)==ERANGE);
   assert(w.base==0xdeadbeefu && w.offset==0xcafebabeu);
   assert(vitrail_historical_use_window(u,0,0x80000,VITRAIL_RELOC_PIXEL,&w)==ERANGE);
   puts("USE windows PASS");

   unsigned word_checks=0;
   for(unsigned left=0;left<16;left++) {
      for(unsigned right=0;right<16;right++) {
         for(unsigned q=0;q<256;q++) {
            uint32_t src=q<<right;
            uint32_t mask=0xffu<<left;
            uint32_t expect=(0xa5a55a5au&~mask)|(q<<left);
            uint32_t sh=(right<<16)|left;
            assert(!vitrail_historical_reloc_word(src,sh,mask,0xa5a55a5au,&v) && v==expect);
            ++word_checks;
         }
      }
   }
   v=0xdeadc0deu;
   assert(vitrail_historical_reloc_word(1,32,UINT32_MAX,0,&v)==ERANGE && v==0xdeadc0deu);
   assert(vitrail_historical_reloc_word(1,32u<<16,UINT32_MAX,0,&v)==ERANGE && v==0xdeadc0deu);
   assert(vitrail_historical_reloc_word(3,1u<<16,UINT32_MAX,0,&v)==ERANGE && v==0xdeadc0deu);
   assert(vitrail_historical_reloc_word(UINT32_MAX,1,UINT32_MAX,0,&v)==ERANGE && v==0xdeadc0deu);
   assert(vitrail_historical_reloc_word(0x100u,0,0xffu,0,&v)==ERANGE && v==0xdeadc0deu);
   assert(vitrail_historical_reloc_word(0,0,0,0,&v)==EINVAL && v==0xdeadc0deu);
   printf("PASS: %lu PDS cases, %u USE cases, %u relocation words\n",
          checks,use_checks,word_checks);
   return 0;
}
