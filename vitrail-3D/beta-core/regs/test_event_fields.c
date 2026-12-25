// SPDX-License-Identifier: MIT
#include "vitrail_sgx535_event_fields.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    const unsigned pos[VITRAIL_EV_COUNT]={31,28,27,25,24,18,14,13,12,3,2,1,0};
    uint32_t known=0;for(unsigned i=0;i<VITRAIL_EV_COUNT;i++)known|=UINT32_C(1)<<pos[i];
    for(unsigned i=0;i<(1u<<VITRAIL_EV_COUNT);i++){
        uint32_t raw=0;for(unsigned j=0;j<VITRAIL_EV_COUNT;j++)if(i&(1u<<j))raw|=UINT32_C(1)<<pos[j];
        struct vitrail_sgx535_event_report r=vitrail_sgx535_decode_events(raw,0,0,0x11223344);
        assert(r.events==i&&r.raw_events==raw&&r.raw_bif_fault==0x11223344&&!r.unknown_events);
        r=vitrail_sgx535_decode_events(raw|~known,0,0,0);
        assert(r.events==i&&r.unknown_events==~known);
    }
    for(unsigned i=0;i<65536;i++){
        struct vitrail_sgx535_event_report r=vitrail_sgx535_decode_events(0,0,i,0);
        assert(r.requesters==((i>>1)&0x1ff)&&r.pf_n_rw==!!(i&0x4000));
        assert(r.unknown_bif_bits==(i&~0x43feu)&&r.may_be_fault==!!(i&0x3fff));
    }
    struct vitrail_sgx535_event_report r=vitrail_sgx535_decode_events(1u<<18,1u<<4,0,0);
    assert(r.requester_fault&&r.may_be_fault&&r.events==(1u<<VITRAIL_EV_PIXEL_END));
    r=vitrail_sgx535_decode_events(0,0xffffffffu,0,0);
    assert(r.unknown_events2==0xffffffefu);
    puts("PASS 16384 event combinations, 65536 BIF values, requester fault priority; no GPU execution");
}
