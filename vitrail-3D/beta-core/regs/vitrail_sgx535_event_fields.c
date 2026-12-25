// SPDX-License-Identifier: MIT
#include "vitrail_sgx535_event_fields.h"
static const unsigned event_bit[VITRAIL_EV_COUNT] = {
    31,28,27,25,24,18,14,13,12,3,2,1,0
};
struct vitrail_sgx535_event_report vitrail_sgx535_decode_events(
    uint32_t e,uint32_t e2,uint32_t bif,uint32_t fault)
{
    struct vitrail_sgx535_event_report r={0};
    r.raw_events=e;r.raw_events2=e2;r.raw_bif_status=bif;r.raw_bif_fault=fault;
    uint32_t known=0;
    for(unsigned i=0;i<VITRAIL_EV_COUNT;i++){
        uint32_t mask=UINT32_C(1)<<event_bit[i];
        known|=mask;if(e&mask)r.events|=(uint16_t)(1u<<i);
    }
    r.unknown_events=e&~known;
    r.requester_fault=(e2&(1u<<4))!=0;
    r.unknown_events2=e2&~(1u<<4);
    for(unsigned i=0;i<VITRAIL_REQ_COUNT;i++)
        if(bif&(1u<<(i+1)))r.requesters|=(uint16_t)(1u<<i);
    r.pf_n_rw=(bif&(1u<<14))!=0;
    r.unknown_bif_bits=bif&~UINT32_C(0x43fe);
    const unsigned fault_events=(1u<<VITRAIL_EV_TA_DPM_FAULT)|
       (1u<<VITRAIL_EV_ZLS_OOM)|(1u<<VITRAIL_EV_DPM_GLOBAL_OOM)|
       (1u<<VITRAIL_EV_DPM_MT_OOM);
    /* Status bits 0..13 are a documented fault field, including unnamed
     * values. No inference of successful retirement from other bits. */
    r.may_be_fault=r.requester_fault||(bif&UINT32_C(0x3fff))||(r.events&fault_events);
    return r;
}
