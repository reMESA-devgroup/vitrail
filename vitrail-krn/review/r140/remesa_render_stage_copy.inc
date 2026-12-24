/* SPDX-License-Identifier: GPL-2.0-only */
/* Copy two private stage BOs using the same typed encoder, exact private
 * root, IRQ source ledger and serial execution lease as the GEM path.
 * Stage BOs are never exported/imported/mmap'ed: the file and endpoint locks
 * exclude CPU leases. No external DMA fence is needed for these BOs. */
#include "remesa_render_copy_uapi.h"
#include "remesa_twod_native.h"
#include "remesa_mmu_private.h"
struct remesa_stage_copy_job {
 struct remesa_twod_reservation guard;
 struct remesa_mmu_private *owner;
 struct remesa_mmu_allowed_binding maps[2];
 bool power,claimed,reserved,guarded;
};
static int stage_copy_surface(struct remesa_gem_memory *s,
 const struct remesa_render_copy_image *image,struct remesa_twod_surface *surface,
 struct remesa_mmu_allowed_binding *map,u32 access)
{
 struct backing *b=&s->bo[REMESA_MEMORY_ID_SLOT(image->handle)];
 if(image->binding||!image->handle||!b->live||b->generation!=REMESA_MEMORY_ID_GENERATION(image->handle))return -ENOENT;
 if(b->imported||!b->initialized||!b->pinned||!b->reserved||!b->pages||!b->inserted||
    (u64)b->inserted*PAGE_SIZE!=b->gem.size||b->lease||b->holds||b->quarantine||
    b->input_seal||b->cpu||atomic_read(&b->color_vmas)){
  pr_info_ratelimited("reMESA stage 2D: backing refuse handle=%u access=%u import=%u init=%u pinned=%u reserved=%u pages=%u inserted=%u footprint=%u lease=%u holds=%u quarantine=%u seal=%u cpu=%u cached=%u color_vmas=%d\n",
      image->handle,access,!!b->imported,b->initialized,b->pinned,b->reserved,!!b->pages,!!b->inserted,
      (u64)b->inserted*PAGE_SIZE==b->gem.size,b->lease,b->holds,b->quarantine,b->input_seal,
      !!b->cpu,!!b->cached_job_view,atomic_read(&b->color_vmas));
  return -EACCES;
 }
 /* Only the established surface arena, not program/parameter memory. */
 if(b->va.start<0x40000000ULL||b->va.start>0x50000000ULL-b->gem.size||
    b->va.end!=b->va.start+b->gem.size-1)return -ERANGE;
 /* A surface just sampled by a retired 3D job may retain an internal
  * cached CPU vmap from remesa_gem_job_snapshot_selected.  It is not a
  * live lease.  Reclaim only that mapping, never pages or user mappings,
  * while the stage 2D caller holds s->lock with an idle endpoint.
  * Keep the original no-cached-view admission invariant.  Never release
  * a borrowed lease, unfinished job, active private source or a held BO. */
 if(b->cached_job_view){
  unsigned i,k;
  if(s->stage_execution||s->stage_task||s->private_device_lost||s->private_session||
     s->private_source_held||s->private_source_poisoned||s->private_scene_binding_count||
     s->private_work_owned||s->pds_write_guard||s->private_dpm_ids[0]||s->private_dpm_ids[1]||
     !s->pd||s->pd->hw_context!=-1||b->lease_borrowed||
     private_session_idle(s)){
   pr_info_ratelimited("reMESA stage 2D: cached surface vmap not idle handle=%u access=%u\n",image->handle,access);
   return -EACCES;
  }
  for(i=0;i<ARRAY_SIZE(s->jobs);i++){
   if(s->jobs[i].live)return -EACCES;
   for(k=0;k<ARRAY_SIZE(s->jobs[i].cpu_views);k++)
    if(s->jobs[i].cpu_views[k]==b->cached_job_view)return -EACCES;
  }
  vunmap(b->cached_job_view);
  b->cached_job_view=NULL;
  pr_info_ratelimited("reMESA stage 2D: retired cached surface vmap reclaimed handle=%u access=%u\n",
                      image->handle,access);
 }
 if(b->cached_job_view)return -EACCES;
 *surface=(struct remesa_twod_surface){image->handle,b->va.start,b->gem.size,
  image->width,image->height,image->stride,REMESA_TWOD_ARGB8888};
 *map=(struct remesa_mmu_allowed_binding){b->va.start,b->pages,b->inserted,access,0};return 0;
}
static int remesa_gem_stage_2d(struct remesa_gem_memory *s,struct drm_file *file,
 const struct remesa_render_copy_request *r,bool fill)
{
 struct remesa_stage_copy_job *j;struct remesa_twod_copy req={0};struct remesa_twod_copy_plan plan;
 struct drm_psb_private *priv;int e,cleanup;bool uncertain=false;
 bool masked=r&&r->action==REMESA_RENDER_COPY_STAGE_MASKED;
 if(!s||!file||!r||!s->staging_only||s->file!=file||r->context!=s->context||
    r->action!=(fill?REMESA_RENDER_COPY_STAGE_FILL:(masked?REMESA_RENDER_COPY_STAGE_MASKED:REMESA_RENDER_COPY_STAGE)))return -EACCES;
 if(fill){
  if(!r->destination.handle||r->destination.binding||r->source.binding||r->source.handle||
     r->source.width||r->source.height||r->source.stride||r->sy||!r->width||!r->height)return -EINVAL;
 }else if(r->source.handle==r->destination.handle)return -EACCES;
 mutex_lock(&s->lock);
 if(s->stage_execution||s->private_device_lost||s->private_session||!s->pd||s->pd->hw_context!=-1){e=-EOWNERDEAD;goto out;}
 e=private_session_idle(s);if(e)goto out;
 j=kzalloc(sizeof(*j),GFP_KERNEL);if(!j){e=-ENOMEM;goto out;}
 if(fill){
#ifdef REMESA_TWOD_FILL_STREAM
  struct remesa_twod_fill fr={0};
  e=stage_copy_surface(s,&r->destination,&fr.destination,&j->maps[0],REMESA_MMU_GPU_READ|REMESA_MMU_GPU_WRITE);if(e)goto free_job;
  fr.request_base=fr.destination.gpu_address&0xf0000000ULL;
  fr.destination_x=r->dx;fr.destination_y=r->dy;fr.width=r->width;fr.height=r->height;fr.color=r->sx;
  e=remesa_twod_fill_prepare(&fr,&plan);if(e){e=-e;goto free_job;}
#else
  e=-EOPNOTSUPP;goto free_job;
#endif
 }else {
  e=stage_copy_surface(s,&r->source,&req.source,&j->maps[0],REMESA_MMU_GPU_READ);if(e)goto free_job;
  e=stage_copy_surface(s,&r->destination,&req.destination,&j->maps[1],REMESA_MMU_GPU_READ|REMESA_MMU_GPU_WRITE);if(e)goto free_job;
  req.request_base=req.source.gpu_address&0xf0000000ULL;
  req.source_x=r->sx;req.source_y=r->sy;req.destination_x=r->dx;req.destination_y=r->dy;req.width=r->width;req.height=r->height;
  if(masked){
   if(r->flags!=REMESA_RENDER_COPY_MASK_LOW24&&r->flags!=REMESA_RENDER_COPY_MASK_HIGH8){e=-EINVAL;goto free_job;}
   e=remesa_twod_copy_prepare_masked(&req,r->flags==REMESA_RENDER_COPY_MASK_LOW24?0x00ffffffu:0xff000000u,&plan);
  }else e=remesa_twod_copy_prepare_vendor(&req,&plan);
  if(e){e=-e;goto free_job;}
  if(j->maps[0].address>j->maps[1].address)swap(j->maps[0],j->maps[1]);
 }
 priv=s->dev->dev_private;
 if(!gma_power_begin(s->dev,false)){e=-ENODEV;goto free_job;}j->power=true;
 e=sgx535_gma500_exclusive_claim(s->dev);if(e)goto release;j->claimed=true;
 s->stage_execution=true;
 e=remesa_twod_reserve(priv,&j->guard);if(e)goto release;j->reserved=true;
 e=remesa_twod_mmu_guard_acquire(priv,&j->guard,j);if(e)goto release;j->guarded=true;
 e=remesa_mmu_private_prepare(priv->mmu,j->maps,fill?1:2,&j->owner);
 if(e){if(j->owner)goto retain;goto release;}
#ifdef REMESA_TWOD_FILL_STREAM
 if(fill)e=remesa_twod_private_fill_execute(s->dev,j->owner,&j->guard,j,j->maps,&plan,&uncertain);
 else
#endif
 if(masked)e=remesa_twod_private_masked_execute(s->dev,j->owner,&j->guard,j,j->maps,2,&plan,&uncertain);
 else e=remesa_twod_private_execute(s->dev,j->owner,&j->guard,j,j->maps,2,&plan,&uncertain);
 if(uncertain)goto retain;
 if(!e)s->bo[REMESA_MEMORY_ID_SLOT(r->destination.handle)].zero_pristine=false;
release:
 cleanup=remesa_mmu_private_release(&j->owner);if(cleanup)goto retain;
 if(j->guarded){cleanup=remesa_twod_mmu_guard_release(priv,&j->guard,j);if(cleanup)goto retain;}
 if(j->reserved){cleanup=remesa_twod_release(priv,&j->guard);if(cleanup)goto retain;}
 if(j->claimed){s->stage_execution=false;sgx535_gma500_exclusive_release(s->dev);}
 if(j->power)gma_power_end(s->dev);
free_job:kfree(j);goto out;
retain:
 /* The stage holds device/module/backing references, and remains on the
  * retained list. Never free the private root/guard or release PM here. */
 s->stage_copy_retained=j;s->stage_execution=true;s->private_device_lost=true;e=-EOWNERDEAD;
out:mutex_unlock(&s->lock);return e;
}

int remesa_gem_stage_copy(struct remesa_gem_memory *s,struct drm_file *file,
 const struct remesa_render_copy_request *r)
{return remesa_gem_stage_2d(s,file,r,false);}
#ifdef REMESA_TWOD_FILL_STREAM
int remesa_gem_stage_fill(struct remesa_gem_memory *s,struct drm_file *file,
 const struct remesa_render_copy_request *r)
{return remesa_gem_stage_2d(s,file,r,true);}
#endif
