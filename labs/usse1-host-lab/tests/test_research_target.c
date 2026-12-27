/* SPDX-License-Identifier: MIT */
#include "../vitrail_research_target.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
static struct remesa_shader_ir ir_for(unsigned stage,unsigned mask,bool copy)
{
   struct remesa_shader_ir ir={.schema=REMESA_SHADER_IR_SCHEMA,.stage=stage,.count=copy?3:2};
   ir.instructions[0]=(struct remesa_ir_instruction){.op=stage==REMESA_IR_VERTEX?REMESA_IR_INPUT:REMESA_IR_CONSTANT,
      .type=REMESA_IR_FLOAT32,.components=4,.dst=0};
   if(stage==REMESA_IR_FRAGMENT)for(unsigned i=0;i<4;i++)ir.instructions[0].bits[i]=(mask&(1u<<i))?0x3f800000:0;
   if(copy) { ir.instructions[1]=(struct remesa_ir_instruction){.op=REMESA_IR_COPY,.type=REMESA_IR_FLOAT32,.components=4,.dst=1}; for(unsigned c=0;c<4;c++)ir.instructions[1].src[c].channel=c; }
   ir.instructions[ir.count-1]=(struct remesa_ir_instruction){.op=stage==REMESA_IR_VERTEX?REMESA_IR_POSITION:REMESA_IR_COLOR,
      .type=REMESA_IR_FLOAT32,.components=4,.dst=REMESA_SHADER_IR_NO_REGISTER,.src={{copy?1:0,0}}};
   return ir;
}
int main(void)
{
   unsigned pass=0,refuse=0;
   struct remesa_pds_block_request block[2];
   for(unsigned i=0;i<2;i++)block[i]=(struct remesa_pds_block_request){.operation=1,.generation=2,
       .allocation={.allocation_cookie=3+i,.owner_cookie=5,.mapping_generation=6+i,.address=0x10000+i*0x1000,.bytes=4096,.allocation_bytes=4096},
       .data_bytes=48,.code_bytes=64,.code_alignment=64};
   for(unsigned target=1;target<=2;target++)for(unsigned bits=28;bits<=32;bits+=4)
    for(unsigned mask=8;mask<16;mask++)for(unsigned alias=0;alias<4;alias++){
      struct remesa_shader_ir ir[2]={ir_for(REMESA_IR_VERTEX,0,alias&1),ir_for(REMESA_IR_FRAGMENT,mask,alias&2)};
      struct vitrail_research_pair plan={0}, old;
      assert(!vitrail_research_compile_pair(target,VITRAIL_RESEARCH_HOST_SCALAR,ir,block,bits,&plan));
      assert(!vitrail_research_recheck_pair(target,ir,block,bits,&plan));
      for(unsigned i=0;i<2;i++){
         struct remesa_usse_program scalar;
         struct remesa_pds_request request;
         struct remesa_pds_plan direct;
         assert(!remesa_usse_lower(&ir[i],&scalar));
         assert(!remesa_pds_request_from_block(&block[i],&request));
         assert(!remesa_pds_prepare(&scalar,&request,&direct));
         assert(!memcmp(&direct.program,&plan.stage[i].pds.program,sizeof(scalar)));
         assert(direct.program_identity==plan.stage[i].pds.program_identity);
         assert(!remesa_pds_validate_binding(&scalar,&plan.stage[i].pds,&request));
         pass++;
      }
      old=plan;
      assert(vitrail_research_compile_pair(target,VITRAIL_RESEARCH_NATIVE,ir,block,bits,&plan)==ENOTSUP);
      assert(!memcmp(&plan,&old,sizeof(plan)));refuse++;
      ir[1].instructions[0].bits[3]=0; /* valid-looking alpha0: old profile refuses */
      assert(vitrail_research_compile_pair(target,VITRAIL_RESEARCH_HOST_SCALAR,ir,block,bits,&plan)==ENOTSUP);
      assert(!memcmp(&plan,&old,sizeof(plan)));refuse++;
      ir[1].instructions[0].bits[3]=0x3f800000;
      block[1].allocation.owner_cookie++;
      assert(vitrail_research_compile_pair(target,VITRAIL_RESEARCH_HOST_SCALAR,ir,block,bits,&plan)==ESTALE);
      assert(!memcmp(&plan,&old,sizeof(plan)));refuse++;
      block[1].allocation.owner_cookie--;
      block[1].generation++;
      assert(vitrail_research_recheck_pair(target,ir,block,bits,&old)==ESTALE);refuse++;
      block[1].generation--;
      block[1].allocation.address=block[0].allocation.address+2048;
      assert(vitrail_research_compile_pair(target,VITRAIL_RESEARCH_HOST_SCALAR,ir,block,bits,&plan)==EINVAL);
      assert(!memcmp(&plan,&old,sizeof(plan)));refuse++;
      block[1].allocation.address=0x11000;
      block[1].allocation.mapping_generation++;
      assert(vitrail_research_recheck_pair(target,ir,block,bits,&old)==ESTALE);refuse++;
      block[1].allocation.mapping_generation--;
      assert(vitrail_research_recheck_pair(target==1?2:1,ir,block,bits,&old)==EINVAL);refuse++;
      plan.stage[1].pds.relocations[0].bytes++;
      assert(vitrail_research_recheck_pair(target,ir,block,bits,&plan)!=0);refuse++;
   }
   for(unsigned target=1;target<=2;target++) {
      struct remesa_shader_ir ir[2]={{.schema=1,.stage=REMESA_IR_VERTEX,.count=1},{.schema=1,.stage=REMESA_IR_FRAGMENT,.count=1}};
      ir[0].instructions[0]=(struct remesa_ir_instruction){.op=REMESA_IR_POSITION_TEX0_VERTEX,.dst=REMESA_SHADER_IR_NO_REGISTER,.type=REMESA_IR_FLOAT32,.components=4};
      ir[1].instructions[0]=(struct remesa_ir_instruction){.op=REMESA_IR_TEXTURE2D_FRAGMENT,.dst=REMESA_SHADER_IR_NO_REGISTER,.type=REMESA_IR_FLOAT32,.components=4};
      struct remesa_shader_vertex_layout layout, old;
      assert(!vitrail_research_texture_semantics(target,ir,&layout));
      assert(layout.position_components==4 && layout.texcoord_components==2);
      old=layout;
      struct vitrail_research_pair plan,before;
      memset(&plan,0x33,sizeof(plan));memcpy(&before,&plan,sizeof(plan));
      assert(vitrail_research_compile_pair(target,VITRAIL_RESEARCH_HOST_SCALAR,ir,block,28,&plan)==ENOTSUP);
      assert(!memcmp(&plan,&before,sizeof(plan)));
      ir[1].instructions[0].input_slot=1;
      assert(vitrail_research_texture_semantics(target,ir,&layout)==ENOTSUP);
      assert(!memcmp(&layout,&old,sizeof(layout)));
      refuse+=2;
   }
   printf("PASS: %u stage lower/PDS parity results, %u atomic/refusal checks, 2 canonical textured semantics (not lowerable), native disabled\n",pass,refuse);
   return 0;
}
