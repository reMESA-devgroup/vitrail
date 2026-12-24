/* SPDX-License-Identifier: MIT */
#include "vitrail_burst.h"
#include <errno.h>
#include <limits.h>
#include <stdint.h>

#define VB_MAX_SAMPLE_US UINT64_C(10000000)
static uint64_t min64(uint64_t a,uint64_t b){return a<b?a:b;}
static uint64_t add_sat(uint64_t a,uint64_t b){return b>UINT64_MAX-a?UINT64_MAX:a+b;}
static uint64_t mul_sat(uint64_t a,unsigned b){return b&&a>UINT64_MAX/b?UINT64_MAX:a*b;}
/* Conservative upper estimate; based on observed retired times, not a claim of
 * a hardware latency guarantee. */
static uint64_t estimate(const struct vb_sample *s) {
 return add_sat(s->mean_us,mul_sat(s->deviation_us,2));
}
int vb_observe(struct vb_history *h,enum vb_profile p,unsigned draws,
               uint64_t duration,bool retired,bool ambiguous)
{
 if(!h)return EINVAL;
 if(ambiguous){h->blocked=true;return EOWNERDEAD;}
 if((unsigned)p>=VB_PROFILE_COUNT||draws<1||draws>VB_MAX_DRAWS)return EINVAL;
 if(h->blocked)return EOWNERDEAD;
 if(!retired)return EAGAIN; /* NEVER learn a refused or uncertain sample */
 if(!duration||duration>VB_MAX_SAMPLE_US)return ERANGE;
 struct vb_sample *s=&h->sample[p][draws];
 if(!s->count){s->mean_us=duration;s->deviation_us=0;s->count=1;return 0;}
 uint64_t error=duration>s->mean_us?duration-s->mean_us:s->mean_us-duration;
 s->mean_us=(s->mean_us*7+duration+4)/8;
 s->deviation_us=(s->deviation_us*7+error+4)/8;
 if(s->count<UINT_MAX)s->count++;
 return 0;
}
static bool within(uint64_t used,uint64_t limit,uint64_t increment)
{return limit&&used<=limit&&increment<=limit-used;}
static bool headroom(uint64_t used,uint64_t limit,uint64_t increment)
{
 if(!within(used,limit,increment))return false;
 /* do not consume the last quarter of either measured budget. */
 return used+increment <= limit-limit/4;
}
int vb_plan(const struct vb_history *h,const struct vb_request *r,struct vb_plan *out)
{
 if(!h||!r||!out||(unsigned)r->profile>=VB_PROFILE_COUNT||
    !r->qualified_max||r->qualified_max>VB_MAX_DRAWS||
    r->pending>r->qualified_max||(r->pending&&r->first_queued_us>r->now_us))
  return EINVAL;
 struct vb_plan v={VB_EMPTY,VB_REASON_NONE,0,0};
 if(h->blocked){v.action=VB_BLOCKED;v.reason=VB_REASON_STOP;*out=v;return 0;}
 if(r->barrier||(r->pending&&r->candidate_ready&&!r->compatible)){
  v.action=r->pending?VB_FLUSH:VB_EMPTY;v.reason=VB_REASON_BARRIER;
  v.submit_count=r->pending;*out=v;return 0;
 }
 if(!r->pending&&!r->candidate_ready){*out=v;return 0;}
 if(r->candidate_ready&&
    ((r->memory_known&&!within(r->memory_used,r->memory_limit,r->candidate_bytes))||
     (r->dpm_known&&!within(r->dpm_used,r->dpm_limit,r->candidate_dpm)))){
  v.action=r->pending?VB_FLUSH:VB_BACKPRESSURE;
  v.reason=VB_REASON_PRESSURE;v.submit_count=r->pending;*out=v;return 0;
 }
 const struct vb_sample *single=&h->sample[r->profile][1];
 const struct vb_sample *pair=&h->sample[r->profile][2];
 bool fit=r->memory_known&&r->dpm_known&&
          headroom(r->memory_used,r->memory_limit,r->candidate_ready?r->candidate_bytes:0)&&
          headroom(r->dpm_used,r->dpm_limit,r->candidate_ready?r->candidate_dpm:0);
 unsigned cap=(fit&&r->qualified_max>=2)?2:1;
 if(!single->count)cap=1;
 if(pair->count>=4&&estimate(pair)>=mul_sat(estimate(single),2))cap=1;
 /* Never drop/split an already admitted queue on changing pressure: drain
  * that exact queue before accepting more. Existing admission owns its safety. */
 if(r->pending>=cap || (r->pending&&(!fit||!single->count))){
  v.action=VB_FLUSH;v.submit_count=r->pending;
  v.reason=!fit?VB_REASON_PRESSURE:!single->count?VB_REASON_NO_EVIDENCE:VB_REASON_CAP;
  *out=v;return 0;
 }
 unsigned count=r->pending+(r->candidate_ready?1u:0u);
 if(!count){*out=v;return 0;}
 bool append=r->candidate_ready;
 if(count>=cap||cap==1){
  v.action=append?VB_APPEND_FLUSH:VB_FLUSH;v.submit_count=count;
  v.reason=!fit?VB_REASON_PRESSURE:!single->count?VB_REASON_NO_EVIDENCE:VB_REASON_CAP;
  *out=v;return 0;
 }
 uint64_t estimate_next=pair->count?estimate(pair):mul_sat(estimate(single),2);
 /* Unknown timer => never defer an admitted draw. A deadline that cannot
  * be met even without waiting likewise requires immediate submission. */
 const uint64_t wait_limit[VB_PROFILE_COUNT]={1000,2000,5000};
 uint64_t first=r->pending?r->first_queued_us:r->now_us;
 uint64_t deadline=add_sat(first,wait_limit[r->profile]);
 if(r->present_deadline_us){
  uint64_t latest=r->present_deadline_us>estimate_next?r->present_deadline_us-estimate_next:0;
  deadline=min64(deadline,latest);
 }
 if(!r->timer_guaranteed||deadline<=r->now_us){
  v.action=append?VB_APPEND_FLUSH:VB_FLUSH;v.submit_count=count;
  v.reason=VB_REASON_DEADLINE;*out=v;return 0;
 }
 v.action=append?VB_APPEND_WAIT:VB_WAIT;v.reason=VB_REASON_WAIT;v.wake_us=deadline;
 *out=v;return 0;
}
