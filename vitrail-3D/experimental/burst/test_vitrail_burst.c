/* SPDX-License-Identifier: MIT */
#include "vitrail_burst.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
static struct vb_request req(void){
 return (struct vb_request){.profile=VB_BALANCED,.qualified_max=2,.candidate_ready=true,.compatible=true,
 .memory_known=true,.dpm_known=true,.timer_guaranteed=true,.memory_used=10,.memory_limit=100,
 .candidate_bytes=5,.dpm_used=10,.dpm_limit=100,.candidate_dpm=5,.now_us=10000,.present_deadline_us=600000};
}
int main(void){
 struct vb_history h={0};struct vb_plan p;struct vb_request r=req();
 assert(!vb_plan(&h,&r,&p)&&p.action==VB_APPEND_FLUSH&&p.submit_count==1);
 for(unsigned i=0;i<8;i++){assert(!vb_observe(&h,VB_BALANCED,1,255000,true,false));assert(!vb_observe(&h,VB_BALANCED,2,265000,true,false));}
 assert(!vb_plan(&h,&r,&p)&&p.action==VB_APPEND_WAIT&&p.wake_us==12000);
 r.pending=1;r.first_queued_us=10000;r.candidate_ready=false;r.now_us=12000;
 assert(!vb_plan(&h,&r,&p)&&p.action==VB_FLUSH&&p.submit_count==1);
 r.now_us=11000;r.candidate_ready=true;
 assert(!vb_plan(&h,&r,&p)&&p.action==VB_APPEND_FLUSH&&p.submit_count==2);
 r.compatible=false;
 assert(!vb_plan(&h,&r,&p)&&p.action==VB_FLUSH&&p.submit_count==1);
 r.compatible=true;r.barrier=true;
 assert(!vb_plan(&h,&r,&p)&&p.action==VB_FLUSH&&p.submit_count==1);
 r.barrier=false;r.memory_used=99;
 assert(!vb_plan(&h,&r,&p)&&p.action==VB_FLUSH&&p.submit_count==1);
 r=req();r.memory_used=99;assert(!vb_plan(&h,&r,&p)&&p.action==VB_BACKPRESSURE&&p.submit_count==0);
 r=req();r.dpm_used=UINT64_MAX;assert(!vb_plan(&h,&r,&p)&&p.action==VB_BACKPRESSURE&&p.submit_count==0);
 r=req();r.dpm_known=false;
 assert(!vb_plan(&h,&r,&p)&&p.action==VB_APPEND_FLUSH&&p.submit_count==1);
 r=req();r.timer_guaranteed=false;
 assert(!vb_plan(&h,&r,&p)&&p.action==VB_APPEND_FLUSH&&p.submit_count==1);
 r=req();r.present_deadline_us=16000;
 assert(!vb_plan(&h,&r,&p)&&p.action==VB_APPEND_FLUSH&&p.submit_count==1);
 r=req();r.qualified_max=1;
 assert(!vb_plan(&h,&r,&p)&&p.action==VB_APPEND_FLUSH&&p.submit_count==1);
 /* property sweep: no queue loss, no over-cap submit, no illegal defer */
 unsigned cases=0;
 for(unsigned profile=0;profile<VB_PROFILE_COUNT;profile++)
 for(unsigned cap=1;cap<=2;cap++)
 for(unsigned pending=0;pending<=cap;pending++)
 for(unsigned bits=0;bits<128;bits++)
 for(unsigned pressure=0;pressure<3;pressure++){
  r=req();r.profile=(enum vb_profile)profile;r.qualified_max=cap;r.pending=pending;
  r.first_queued_us=9000;r.candidate_ready=bits&1;r.compatible=bits&2;r.barrier=bits&4;
  r.memory_known=bits&8;r.dpm_known=bits&16;r.timer_guaranteed=bits&32;
  r.present_deadline_us=(bits&64)?11000:600000;
  r.memory_used=pressure==1?90:10;r.dpm_used=pressure==2?90:10;
  assert(!vb_plan(&h,&r,&p)); assert(p.submit_count<=cap);
  if(p.action==VB_APPEND_WAIT||p.action==VB_WAIT){
   assert(r.timer_guaranteed&&r.memory_known&&r.dpm_known&&!r.barrier&&pressure==0);
   assert(p.wake_us>r.now_us&&p.wake_us<=r.now_us+5000);
   assert(!pending||r.compatible||!r.candidate_ready);
  }
  if(p.action==VB_FLUSH)assert(p.submit_count==pending&&pending);
  if(p.action==VB_APPEND_FLUSH)assert(r.candidate_ready&&p.submit_count==pending+1);
  if(p.action==VB_EMPTY)assert(!pending);
  cases++;
 }
 struct vb_history old=h;
 assert(vb_observe(&h,VB_BALANCED,1,100,false,false)==EAGAIN&&!memcmp(&old,&h,sizeof h));
 assert(vb_observe(&h,VB_PROFILE_COUNT,0,1,false,true)==EOWNERDEAD);
 r=req(); assert(!vb_plan(&h,&r,&p)&&p.action==VB_BLOCKED);
 printf("PASS: %u adaptive policy combinations plus timing, refusal, queue/order, pressure and ambiguity controls\n",cases);
 return 0;
}
