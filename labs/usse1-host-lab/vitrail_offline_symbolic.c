/* SPDX-License-Identifier: MIT */
#include "vitrail_offline_symbolic.h"
#include <errno.h>
#include <string.h>
static int
block_request(const struct remesa_pds_block_request *b,unsigned bits,
              struct remesa_pds_request *out)
{
   if(!b || !bits || bits>63)
      return EINVAL;
   const uint64_t limit=UINT64_C(1)<<bits;
   const struct remesa_pds_binding *a=&b->allocation;
   if(a->address>=limit || a->allocation_bytes>limit-a->address)
      return EOVERFLOW;
   return remesa_pds_request_from_block(b,out);
}
int
vitrail_offline_pds_prepare(const struct remesa_usse_program *program,
                            const struct remesa_pds_block_request *block,
                            unsigned bits,struct vitrail_offline_pds_plan *out)
{
   if(!program || !out)
      return EINVAL;
   struct vitrail_offline_pds_plan plan={.synthetic_address_bits=bits};
   struct remesa_pds_request request;
   int e=block_request(block,bits,&request);
   if(e)return e;
   e=remesa_pds_prepare(program,&request,&plan.pds);
   if(!e)*out=plan;
   return e;
}
int
vitrail_offline_pds_recheck(const struct remesa_usse_program *program,
                            const struct remesa_pds_block_request *block,
                            unsigned bits,const struct vitrail_offline_pds_plan *plan)
{
   if(!program || !plan || plan->synthetic_address_bits!=bits)
      return EINVAL;
   struct remesa_pds_request request;
   int e=block_request(block,bits,&request);
   if(e)return e;
   return remesa_pds_validate_binding(program,&plan->pds,&request);
}
int
vitrail_offline_triangles(const void *data,size_t bytes,unsigned width,
                          unsigned count,int32_t bias,uint32_t vertex_count,
                          struct remesa_hre_index_plan *out)
{
   if(!out || !vertex_count || !count || count%3)
      return EINVAL;
   struct remesa_hre_index_plan snapshot={0};
   int e=remesa_hre_index_plan(data,bytes,width,count,bias,false,0,0,&snapshot);
   if(e)return e;
   if(snapshot.max>=vertex_count)
      return EINVAL;
   *out=snapshot;
   return 0;
}
