/* SPDX-License-Identifier: MIT */
#ifndef VITRAIL_TEXTURE_RESIDENCY_H
#define VITRAIL_TEXTURE_RESIDENCY_H
#include "pipe/p_state.h"

/* This is storage policy only, after pipe_screen format and layout validation.
 * A CPU upload image does not grant rendering, sampling or sharing rights. */
static inline bool
remesa_texture_staging_eligible(bool requested, bool native_scene,
                                bool force_resident, bool host_rt,
                                const struct pipe_resource *t)
{
   if (!requested || !native_scene || force_resident || host_rt || !t ||
       t->target != PIPE_TEXTURE_2D || t->depth0 != 1 ||
       t->array_size != 1 || t->nr_samples > 1 || t->nr_storage_samples > 1)
      return false;

   if (t->bind == PIPE_BIND_SAMPLER_VIEW)
      return t->format == PIPE_FORMAT_R8G8B8A8_UNORM ||
             t->format == PIPE_FORMAT_B8G8R8A8_UNORM;

   /* Combined BGRA images may be kept as upload-only mip storage. The COLOR
    * promotion path admits single-level storage only. Explicit sharing,
    * scanout/linear/display and depth bindings are not admitted. */
   return t->bind == (PIPE_BIND_RENDER_TARGET | PIPE_BIND_SAMPLER_VIEW) &&
          t->format == PIPE_FORMAT_B8G8R8A8_UNORM;
}
#endif
