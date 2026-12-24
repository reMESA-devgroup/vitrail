/* SPDX-License-Identifier: GPL-2.0-only */
/* Host fixture extract of the validated kernel admission functions. */
static int private_session_idle(struct remesa_gem_memory *s)
{
 unsigned i;
 if(s->stream_bound||s->executor)return -EBUSY;
 for(i=0;i<8;i++)if(s->jobs[i].live)return -EBUSY;
 for(i=0;i<OBJECTS;i++)if(s->bo[i].lease||s->bo[i].holds||s->bo[i].quarantine||
                         atomic_read(&s->bo[i].color_vmas))return -EBUSY;
 return 0;
}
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
