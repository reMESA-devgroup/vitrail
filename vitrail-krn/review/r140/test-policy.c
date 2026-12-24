/* SPDX-License-Identifier: GPL-2.0-only */
/* Fixture of exact R140 admission path. No kernel or GPU execution.
 * Vunmap is a counting mock, never touches actual mappings. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <errno.h>
typedef uint32_t u32;typedef uint64_t u64;
#define PAGE_SIZE 4096u
#define OBJECTS 4
#define ARRAY_SIZE(x) (sizeof(x)/sizeof((x)[0]))
#define REMESA_MEMORY_ID_SLOT(x) ((x)&3u)
#define REMESA_MEMORY_ID_GENERATION(x) ((x)>>2)
#define REMESA_TWOD_ARGB8888 1
#define pr_info_ratelimited(...) ((void)0)
#define atomic_read(x) (*(x))
struct backing { void *imported,*pages,*cpu,*cached_job_view;u32 generation,inserted,holds,input_seal;bool live,initialized,pinned,reserved,lease,quarantine,lease_borrowed;int color_vmas;struct {u64 size;}gem;struct {u64 start,end;}va;};
struct pd {int hw_context;};
struct remesa_gem_memory {struct backing bo[OBJECTS];struct {bool live;void *cpu_views[20];}jobs[8];struct pd *pd;bool stage_execution,private_device_lost,private_session,private_source_held,private_source_poisoned,private_scene_binding_count,private_work_owned,pds_write_guard,stream_bound,executor;void *stage_task;u32 private_dpm_ids[2];};
struct remesa_render_copy_image{u32 binding,handle,width,height,stride;};
struct remesa_twod_surface{u32 handle;u64 va,bytes;u32 width,height,stride,format;};
struct remesa_mmu_allowed_binding{u64 address;void *pages;u32 page_count,access,cached;};
static unsigned unmaps;static char page,stash;
static void vunmap(void *p){assert(p==&stash);unmaps++;}
#include "candidate-extracted.inc"
static struct pd pd={-1};
static struct remesa_gem_memory s;
static struct remesa_render_copy_image image={0,5,64,64,256};
static struct backing *b;
static unsigned cases;
static struct remesa_twod_surface dst;
static struct remesa_mmu_allowed_binding map;
static void setup(void){
 memset(&s,0,sizeof s);s.pd=&pd;pd.hw_context=-1;image=(struct remesa_render_copy_image){0,5,64,64,256};b=&s.bo[1];*b=(struct backing){.pages=&page,.cached_job_view=&stash,.generation=1,.inserted=4,.live=true,.initialized=true,.pinned=true,.reserved=true,.gem={16384},.va={0x40010000,0x40013fff}};unmaps=0;
 memset(&dst,0xcc,sizeof dst);memset(&map,0xcc,sizeof map);
}
static void neg(int expected){
 struct remesa_gem_memory before=s;struct remesa_twod_surface od=dst;struct remesa_mmu_allowed_binding om=map;
 assert(stage_copy_surface(&s,&image,&dst,&map,1)==expected);
 assert(!memcmp(&before,&s,sizeof s)&&!memcmp(&dst,&od,sizeof dst)&&!memcmp(&map,&om,sizeof map)&&unmaps==0);cases++;
}
static void pos(unsigned expected){
 struct remesa_gem_memory before=s;
 assert(stage_copy_surface(&s,&image,&dst,&map,3)==0);
 before.bo[1].cached_job_view=NULL;
 assert(!memcmp(&before,&s,sizeof s)&&unmaps==expected);
 assert(dst.handle==5&&dst.va==b->va.start&&dst.bytes==b->gem.size&&dst.width==64&&dst.height==64&&dst.stride==256);
 assert(map.address==b->va.start&&map.pages==b->pages&&map.page_count==4&&map.access==3&&map.cached==0);cases++;
}
#define NEG(field,value,code) do{setup();field=value;neg(code);}while(0)
int main(void){
 setup();pos(1);setup();b->cached_job_view=NULL;pos(0);
 NEG(image.binding,1,-ENOENT);NEG(image.handle,0,-ENOENT);NEG(b->live,false,-ENOENT);NEG(b->generation,2,-ENOENT);
 NEG(b->imported,&page,-EACCES);NEG(b->initialized,false,-EACCES);NEG(b->pinned,false,-EACCES);NEG(b->reserved,false,-EACCES);
 NEG(b->pages,NULL,-EACCES);NEG(b->inserted,0,-EACCES);NEG(b->inserted,1,-EACCES);NEG(b->lease,true,-EACCES);NEG(b->holds,1,-EACCES);
 NEG(b->quarantine,true,-EACCES);NEG(b->input_seal,1,-EACCES);NEG(b->cpu,&stash,-EACCES);NEG(b->color_vmas,1,-EACCES);
 NEG(b->va.start,0x30000000,-ERANGE);NEG(b->va.end,0x40014000,-ERANGE);
 NEG(b->lease_borrowed,true,-EACCES);NEG(s.stage_execution,true,-EACCES);NEG(s.stage_task,&page,-EACCES);
 NEG(s.private_device_lost,true,-EACCES);NEG(s.private_session,true,-EACCES);NEG(s.private_source_held,true,-EACCES);
 NEG(s.private_source_poisoned,true,-EACCES);NEG(s.private_scene_binding_count,true,-EACCES);NEG(s.private_work_owned,true,-EACCES);
 NEG(s.pds_write_guard,true,-EACCES);NEG(s.private_dpm_ids[0],1,-EACCES);NEG(s.private_dpm_ids[1],1,-EACCES);
 NEG(s.pd,NULL,-EACCES);NEG(pd.hw_context,0,-EACCES);NEG(s.stream_bound,true,-EACCES);NEG(s.executor,true,-EACCES);
 NEG(s.jobs[7].live,true,-EACCES);NEG(s.jobs[7].cpu_views[19],&stash,-EACCES);
 NEG(s.bo[3].lease,true,-EACCES);NEG(s.bo[3].holds,1,-EACCES);NEG(s.bo[3].quarantine,true,-EACCES);NEG(s.bo[3].color_vmas,1,-EACCES);
 printf("PASS %u exact extracted policy checks; only idle cached vmap cleared, all guards unchanged, pages/VA/payload disjoint; mock only\\n",cases);return 0;
}
