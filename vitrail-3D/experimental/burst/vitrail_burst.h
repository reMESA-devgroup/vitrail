/* SPDX-License-Identifier: MIT */
#ifndef VITRAIL_BURST_H
#define VITRAIL_BURST_H
#include <stdbool.h>
#include <stdint.h>
/* Physical lane must supply its independently qualified maximum; the first
 * candidate intentionally cannot batch more than two API draws. */
#define VB_MAX_DRAWS 2u
enum vb_profile { VB_INTERACTIVE, VB_BALANCED, VB_THROUGHPUT, VB_PROFILE_COUNT };
enum vb_action { VB_EMPTY, VB_FLUSH, VB_APPEND_FLUSH, VB_APPEND_WAIT, VB_WAIT, VB_BACKPRESSURE, VB_BLOCKED };
enum vb_reason { VB_REASON_NONE, VB_REASON_BARRIER, VB_REASON_PRESSURE, VB_REASON_DEADLINE,
 VB_REASON_CAP, VB_REASON_WAIT, VB_REASON_NO_EVIDENCE, VB_REASON_DRAIN, VB_REASON_STOP };
struct vb_sample { uint64_t mean_us, deviation_us; unsigned count; };
struct vb_history { struct vb_sample sample[VB_PROFILE_COUNT][VB_MAX_DRAWS+1]; bool blocked; };
/* pending is an already admitted ordered queue. candidate_ready means that
 * the caller is considering adding exactly one API draw, never reordering.
 * compatibility and barrier are supplied by the existing immutable state/
 * attachment/fence validator. All resource values use caller-owned units. */
struct vb_request {
 enum vb_profile profile;
 unsigned pending, qualified_max;
 bool candidate_ready, compatible, barrier;
 bool memory_known, dpm_known, timer_guaranteed;
 uint64_t memory_used, memory_limit, candidate_bytes;
 uint64_t dpm_used, dpm_limit, candidate_dpm;
 uint64_t now_us, first_queued_us, present_deadline_us; /* zero deadline is unconstrained */
};
struct vb_plan { enum vb_action action; enum vb_reason reason;
 unsigned submit_count; uint64_t wake_us; };
/* Retired timings and immutable request only. Nothing submits to the GPU. */
int vb_observe(struct vb_history *, enum vb_profile, unsigned draws,
               uint64_t duration_us, bool retired, bool ambiguous);
int vb_plan(const struct vb_history *, const struct vb_request *, struct vb_plan *);
#endif
