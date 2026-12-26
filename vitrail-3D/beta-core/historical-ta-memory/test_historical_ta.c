/* SPDX-License-Identifier: GPL-2.0-only */
#include "vitrail_historical_ta.h"
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
   struct vitrail_historical_ta_plan p;
   unsigned sizing=0, reload_cases=0;
   for(uint32_t pages=1;pages<=65536;pages++){
      assert(!vitrail_historical_ta_plan(pages,4096,&p));
      assert(p.hw_data_bytes==pages*4096 && p.parameter_bytes==pages*4096);
      assert(p.parameter_alignment==0x100000 && p.opaque_cookie_words==16);
      ++sizing;
   }
   assert(!vitrail_historical_ta_plan(8192,4096,&p));
   printf("8192 pages: table=%u parameter=%u combined=%llu bytes\n",
          p.hw_data_bytes,p.parameter_bytes,
          (unsigned long long)p.hw_data_bytes+p.parameter_bytes);
   struct vitrail_historical_ta_plan saved=p;
   assert(vitrail_historical_ta_plan(0,4096,&p)==EINVAL && p.pages==saved.pages);
   assert(vitrail_historical_ta_plan(1,3072,&p)==EINVAL && p.pages==saved.pages);
   assert(vitrail_historical_ta_plan(1048576,4096,&p)==ERANGE && p.pages==saved.pages);
   struct vitrail_historical_ta_binding b={0x24000000u,0x30000000u};
   assert(!vitrail_historical_ta_binding_check(&p,b));
   struct vitrail_historical_ta_binding wrong=b;wrong.parameter_offset+=4096;
   assert(vitrail_historical_ta_binding_check(&p,wrong)==EINVAL);
   wrong=b;wrong.table_offset++;
   assert(vitrail_historical_ta_binding_check(&p,wrong)==EINVAL);
   wrong=b;wrong.parameter_offset=0xfff00000u;
   assert(vitrail_historical_ta_binding_check(&p,wrong)==ERANGE);
   struct vitrail_historical_ta_plan altered=p;
   altered.parameter_bytes--;
   assert(vitrail_historical_ta_binding_check(&altered,b)==EINVAL);
   for(unsigned have=0;have<2;have++)
     for(unsigned force=0;force<2;force++)
       for(unsigned param_changed=0;param_changed<2;param_changed++)
         for(unsigned table_changed=0;table_changed<2;table_changed++){
           struct vitrail_historical_ta_binding c=b;
           c.parameter_offset+=param_changed*0x100000;
           c.table_offset+=table_changed*4096;
           bool load=!have||force||param_changed||table_changed;
           assert(vitrail_historical_ta_load_flags(b,c,have,force)==(load?0x1fu:0u));
           ++reload_cases;
         }
   printf("PASS: %u sizing cases, %u reload combinations and refusal checks\n",sizing,reload_cases);
   return 0;
}
