// SPDX-License-Identifier: MIT
/* Optional comparison: PSB header from pinned public Linux tree, not bundled. */
#include "vitrail_sgx535_event_fields.h"
#include "psb_reg.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    const uint32_t em[]={ (uint32_t)_PSB_CE_MASTER_INTERRUPT,
      _PSB_CE_TA_DPM_FAULT,_PSB_CE_TWOD_COMPLETE,_PSB_CE_DPM_OUT_OF_MEMORY_ZLS,
      _PSB_CE_DPM_TA_MEM_FREE,_PSB_CE_PIXELBE_END_RENDER,_PSB_CE_SW_EVENT,
      _PSB_CE_TA_FINISHED,_PSB_CE_TA_TERMINATE,_PSB_CE_DPM_REACHED_MEM_THRESH,
      _PSB_CE_DPM_OUT_OF_MEMORY_GBL,_PSB_CE_DPM_OUT_OF_MEMORY_MT,_PSB_CE_DPM_3D_MEM_FREE };
    const uint32_t rm[]={ _PSB_CBI_STAT_FAULT_CACHE,_PSB_CBI_STAT_FAULT_TA,
      _PSB_CBI_STAT_FAULT_VDM,_PSB_CBI_STAT_FAULT_2D,_PSB_CBI_STAT_FAULT_PBE,
      _PSB_CBI_STAT_FAULT_TSP,_PSB_CBI_STAT_FAULT_ISP,_PSB_CBI_STAT_FAULT_USSEPDS,
      _PSB_CBI_STAT_FAULT_HOST };
    for(unsigned i=0;i<VITRAIL_EV_COUNT;i++){
      struct vitrail_sgx535_event_report r=vitrail_sgx535_decode_events(em[i],0,0,0);
      assert(r.events==(1u<<i)&&!r.unknown_events);
    }
    for(unsigned i=0;i<VITRAIL_REQ_COUNT;i++){
      struct vitrail_sgx535_event_report r=vitrail_sgx535_decode_events(0,0,rm[i],0);
      assert(r.requesters==(1u<<i)&&r.may_be_fault&&!r.unknown_bif_bits);
    }
    struct vitrail_sgx535_event_report r=vitrail_sgx535_decode_events(
      0,_PSB_CE2_BIF_REQUESTER_FAULT,_PSB_CBI_STAT_PF_N_RW,0);
    assert(r.requester_fault&&r.pf_n_rw&&!r.unknown_events2&&!r.unknown_bif_bits);
    puts("PASS direct comparison: 13 event bits, nine requester bits and two secondary flags");
}
