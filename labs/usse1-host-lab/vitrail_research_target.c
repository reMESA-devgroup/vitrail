/* SPDX-License-Identifier: MIT */
#include "vitrail_research_target.h"
#include <errno.h>
#include <stdbool.h>
static bool
target_valid(enum vitrail_research_target t)
{
   return t==VITRAIL_RESEARCH_PSB535_HOST_REFERENCE ||
          t==VITRAIL_RESEARCH_USSE1_HOST_EXPERIMENT;
}
static int
pair_inputs(const struct remesa_shader_ir ir[2],
            const struct remesa_pds_block_request block[2])
{
   if(!ir || !block || ir[0].stage!=REMESA_IR_VERTEX ||
      ir[1].stage!=REMESA_IR_FRAGMENT)
      return EINVAL;
   const struct remesa_pds_binding *a=&block[0].allocation,*b=&block[1].allocation;
   if(block[0].operation!=block[1].operation ||
      block[0].generation!=block[1].generation ||
      a->owner_cookie!=b->owner_cookie)
      return ESTALE;
   /* Deliberately require separate symbolic blocks for each stage. This
    * is the CPU experiment's policy, not a hardware aperture restriction. */
   if(a->allocation_cookie==b->allocation_cookie)
      return EINVAL;
   if(a->allocation_bytes>UINT64_MAX-a->address ||
      b->allocation_bytes>UINT64_MAX-b->address)
      return EOVERFLOW;
   if(a->address<b->address+b->allocation_bytes &&
      b->address<a->address+a->allocation_bytes)
      return EINVAL;
   return 0;
}
int
vitrail_research_compile_pair(enum vitrail_research_target target,
                              enum vitrail_research_phase phase,
                              const struct remesa_shader_ir ir[2],
                              const struct remesa_pds_block_request block[2],
                              unsigned bits,struct vitrail_research_pair *out)
{
   if(!target_valid(target) || !out)return EINVAL;
   if(phase==VITRAIL_RESEARCH_NATIVE)return ENOTSUP;
   if(phase!=VITRAIL_RESEARCH_HOST_SCALAR)return EINVAL;
   int e=pair_inputs(ir,block);if(e)return e;
   struct vitrail_research_pair plan={.target=target};
   for(unsigned i=0;i<2;i++){
      struct remesa_usse_program p;
      e=remesa_usse_lower(&ir[i],&p);if(e)return e;
      e=vitrail_offline_pds_prepare(&p,&block[i],bits,&plan.stage[i]);if(e)return e;
   }
   *out=plan;return 0;
}
int
vitrail_research_recheck_pair(enum vitrail_research_target target,
                              const struct remesa_shader_ir ir[2],
                              const struct remesa_pds_block_request block[2],
                              unsigned bits,const struct vitrail_research_pair *plan)
{
   if(!target_valid(target) || !plan || plan->target!=target)return EINVAL;
   int e=pair_inputs(ir,block);if(e)return e;
   for(unsigned i=0;i<2;i++){
      struct remesa_usse_program p;
      e=remesa_usse_lower(&ir[i],&p);if(e)return e;
      e=vitrail_offline_pds_recheck(&p,&block[i],bits,&plan->stage[i]);if(e)return e;
   }
   return 0;
}
int
vitrail_research_texture_semantics(enum vitrail_research_target target,
                                   const struct remesa_shader_ir ir[2],
                                   struct remesa_shader_vertex_layout *out)
{
   if(!target_valid(target) || !ir || !out)return EINVAL;
   int e=remesa_shader_ir_position_tex0_vertex(&ir[0]);if(e)return e;
   e=remesa_shader_ir_fragment_texture2d(&ir[1]);if(e)return e;
   struct remesa_shader_vertex_layout layout={0};
   e=remesa_shader_ir_vertex_layout(&ir[0],&layout);
   if(!e)*out=layout;
   return e;
}
