// SPDX-License-Identifier: MIT
/* Original decoder for numerical fields in Linux v5.10 psb_reg.h
 * (Intel/Imagination, GPL-2.0-only in the original file).
 * No MMIO, interrupt acknowledgement, submission, or recovery operations.
 * Treat raw bits as observations, never as authenticated completion. */
#ifndef VITRAIL_SGX535_EVENT_FIELDS_H
#define VITRAIL_SGX535_EVENT_FIELDS_H
#include <stdint.h>
#include <stdbool.h>
enum vitrail_sgx535_event {
    VITRAIL_EV_MASTER=0, VITRAIL_EV_TA_DPM_FAULT, VITRAIL_EV_2D_COMPLETE,
    VITRAIL_EV_ZLS_OOM, VITRAIL_EV_TA_MEM_FREE, VITRAIL_EV_PIXEL_END,
    VITRAIL_EV_SW, VITRAIL_EV_TA_FINISHED, VITRAIL_EV_TA_TERMINATE,
    VITRAIL_EV_DPM_THRESHOLD, VITRAIL_EV_DPM_GLOBAL_OOM,
    VITRAIL_EV_DPM_MT_OOM, VITRAIL_EV_3D_MEM_FREE, VITRAIL_EV_COUNT
};
enum vitrail_sgx535_requester {
    VITRAIL_REQ_CACHE=0,VITRAIL_REQ_TA,VITRAIL_REQ_VDM,VITRAIL_REQ_2D,
    VITRAIL_REQ_PBE,VITRAIL_REQ_TSP,VITRAIL_REQ_ISP,VITRAIL_REQ_USSE_PDS,
    VITRAIL_REQ_HOST,VITRAIL_REQ_COUNT
};
struct vitrail_sgx535_event_report {
    uint32_t raw_events, raw_events2, raw_bif_status, raw_bif_fault;
    uint16_t events, requesters;
    uint32_t unknown_events, unknown_events2, unknown_bif_bits;
    bool requester_fault, pf_n_rw, may_be_fault;
};
/* A pure interpretation of snapshots from a trusted source. No side effects.
 * pf_n_rw preserves the bit's historical name, not an asserted polarity.
 * unknown_bif_bits includes unnamed bits even within the fault mask. */
struct vitrail_sgx535_event_report vitrail_sgx535_decode_events(
    uint32_t event_status,uint32_t event_status2,uint32_t bif_status,uint32_t bif_fault);
#endif
