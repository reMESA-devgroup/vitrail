/* SPDX-License-Identifier: MIT */
#include "vitrail_texture_binding.h"
#include "vitrail_resource_ref.h"
#include "pipe/p_context.h"
#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <stdio.h>

#define VIEW_LIMIT 1024u
struct texture_view {
   struct pipe_sampler_view base;
   struct pipe_sampler_view descriptor;
   struct pipe_resource *backing;
   struct texture_view *next;
   struct remesa_texture_storage storage[REMESA_TEXTURE_STORAGE_LEVELS];
   unsigned width, height, levels;
   bool destroyed;
};
struct remesa_texture_binding_bank {
   /* Destruction-only Gallium owner. It neither submits nor samples. This
    * proxy outlives the rendering context when a frontend retains a view. */
   struct pipe_context view_owner;
   struct texture_view *views;
   struct texture_view *bound[PIPE_SHADER_TYPES][PIPE_MAX_SHADER_SAMPLER_VIEWS];
   bool invalid[PIPE_SHADER_TYPES][PIPE_MAX_SHADER_SAMPLER_VIEWS];
   unsigned count, live;
   bool closed, fault, gallium_live_only;
   remesa_texture_storage_query query;
   void *query_user;
   remesa_texture_binding_alloc alloc;
   remesa_texture_binding_free release;
   void *alloc_user;
};
static void *
default_alloc(void *p, size_t bytes)
{
   (void)p;
   return calloc(1, bytes);
}
static void
default_free(void *p, void *v)
{
   (void)p;
   free(v);
}
static struct texture_view *
find(struct remesa_texture_binding_bank *b, const struct pipe_sampler_view *v)
{
   for (struct texture_view *t = b->views; t; t = t->next)
      if (&t->base == v)
         return t;
   return NULL;
}
static void
free_closed(struct remesa_texture_binding_bank *b)
{
   if (!b->closed || b->live)
      return;
   struct texture_view *t = b->views;
   while (t) {
      struct texture_view *next = t->next;
      b->release(b->alloc_user, t);
      t = next;
   }
   b->release(b->alloc_user, b);
}
static void
owner_destroy(struct pipe_context *p, struct pipe_sampler_view *v)
{
   /* Gallium calls this when the last view reference is dropped. */
   (void)remesa_texture_view_destroy((struct remesa_texture_binding_bank *)p,
                                     v);
}
static void
owner_release(struct pipe_context *p, struct pipe_sampler_view *view)
{
   struct remesa_texture_binding_bank *b =
      (struct remesa_texture_binding_bank *)p;
   struct texture_view *v = find(b, view);
   if (!v || v->destroyed || v->base.reference.count <= 0)
      return;
   if (!--v->base.reference.count)
      (void)remesa_texture_view_destroy(b, &v->base);
}
struct remesa_texture_binding_bank *
remesa_texture_binding_create(struct pipe_screen *screen,
                              remesa_texture_storage_query query, void *user,
                              remesa_texture_binding_alloc alloc,
                              remesa_texture_binding_free release,
                              void *alloc_user)
{
   if (!screen || !query || (!!alloc != !!release))
      return NULL;
   if (!alloc) {
      alloc = default_alloc;
      release = default_free;
   }
   struct remesa_texture_binding_bank *b = alloc(alloc_user, sizeof(*b));
   if (!b)
      return NULL;
   memset(b, 0, sizeof(*b));
   b->view_owner.screen = screen;
   b->view_owner.sampler_view_destroy = owner_destroy;
   b->view_owner.sampler_view_release = owner_release;
   b->query = query;
   b->query_user = user;
   b->alloc = alloc;
   b->release = release;
   b->alloc_user = alloc_user;
   return b;
}
/* Public entry point used by vitrail_screen.c. */
int
remesa_texture_binding_gallium_live_only(struct remesa_texture_binding_bank *b);

/* Opt-in for the ordinary Gallium reference contract. The caller must never
 * submit a pointer after its final release. Keep the strict lab default,
 * whose tombstones deliberately detect stale raw pointers. */
int
remesa_texture_binding_gallium_live_only(struct remesa_texture_binding_bank *b)
{
   if (!b || b->closed || b->count || b->live)
      return EINVAL;
   b->gallium_live_only = true;
   return 0;
}
static int
storage_valid_with(struct remesa_texture_binding_bank *b, struct pipe_resource *r,
              remesa_texture_storage_query query,void *query_user,
              struct remesa_texture_storage *out)
{
   if (!r || r->screen != b->view_owner.screen ||
       __atomic_load_n(&r->reference.count, __ATOMIC_RELAXED) <= 0)
      return EINVAL;
   const bool cube=r->target==PIPE_TEXTURE_CUBE;
   if ((r->target != PIPE_TEXTURE_2D&&!cube) || !r->width0 || !r->height0 ||
       (cube&&r->width0!=r->height0)||r->depth0 != 1 || r->array_size != (cube?6u:1u) ||
       r->last_level >= REMESA_TEXTURE_STORAGE_LEVELS || r->nr_samples > 1 ||
       r->nr_storage_samples > 1 || r->flags ||
       (r->format != PIPE_FORMAT_R8G8B8A8_UNORM &&
        r->format != PIPE_FORMAT_B8G8R8A8_UNORM &&
        r->format != PIPE_FORMAT_B8G8R8X8_UNORM))
      return ENOTSUP;
   unsigned largest = r->width0 > r->height0 ? r->width0 : r->height0,
            max_level = 0;
   while (largest > 1) {
      largest >>= 1;
      ++max_level;
   }
   if (r->last_level > max_level)
      return EINVAL;
   size_t end = 0;
   for (unsigned level = 0; level <= r->last_level; level++) {
      struct remesa_texture_storage storage = {0};
      int error = query(query_user, r, level, &storage);
      if (error)
         return error > 0 ? error : EPROTO;
      unsigned width = r->width0 >> level, height = r->height0 >> level;
      if (!width)
         width = 1;
      if (!height)
         height = 1;
      uint64_t span = (uint64_t)storage.stride * height;
      if(cube){if(span>UINT64_MAX/6u)return EOVERFLOW;span*=6u;}
      if (!storage.resource_cookie || storage.levels != r->last_level + 1u ||
          storage.width != width || storage.height != height ||
          (storage.stride & 3u) || (uint64_t)width * 4u > storage.stride ||
          storage.offset != end || storage.bytes > UINT32_MAX ||
          storage.offset > storage.bytes ||
          span > storage.bytes - storage.offset ||
          (level && (storage.bytes != out[0].bytes ||
                     storage.resource_cookie != out[0].resource_cookie ||
                     storage.content_epoch != out[0].content_epoch)))
         return EINVAL;
      out[level] = storage;
      end = storage.offset + (size_t)span;
   }
   return 0;
}
static int
storage_valid(struct remesa_texture_binding_bank *b,struct pipe_resource *r,
              struct remesa_texture_storage *out)
{
   return storage_valid_with(b,r,b->query,b->query_user,out);
}
static bool
swizzle_valid(unsigned swizzle)
{
   return swizzle <= PIPE_SWIZZLE_1;
}
static int
acquire_backing(struct pipe_resource *r)
{
   int count = __atomic_load_n(&r->reference.count, __ATOMIC_RELAXED);
   for (;;) {
      if (count <= 0)
         return ESTALE;
      if (count == INT_MAX)
         return EOVERFLOW;
      if (__atomic_compare_exchange_n(&r->reference.count, &count, count + 1,
                                      true, __ATOMIC_RELAXED, __ATOMIC_RELAXED))
         return 0;
   }
}
int
remesa_texture_view_create(struct remesa_texture_binding_bank *b,
                           struct pipe_resource *r,
                           const struct pipe_sampler_view *template,
                           struct pipe_sampler_view **out)
{
   if (out)
      *out = NULL;
   if (!b || !template || !out || b->closed)
      return EINVAL;
   struct remesa_texture_storage storage[REMESA_TEXTURE_STORAGE_LEVELS] = {0};
   int error = storage_valid(b, r, storage);
   if (error)
      return error;
   bool cube=r->target==PIPE_TEXTURE_CUBE;
   if (template->target != r->target || template->format != r->format ||
       template->astc_decode_format || template->is_tex2d_from_buf ||
       template->u.tex.first_layer || template->u.tex.last_layer!=(cube?5u:0u) ||
       !swizzle_valid(template->swizzle_r) ||
       !swizzle_valid(template->swizzle_g) ||
       !swizzle_valid(template->swizzle_b) ||
       !swizzle_valid(template->swizzle_a))
      return ENOTSUP;
   if (template->u.tex.first_level > template->u.tex.last_level ||
       template->u.tex.last_level > r->last_level)
      return EINVAL;
   /* The existing atomic resource helper acquires exactly one reference.
    * Reject the signed-counter limit before allocation or acquisition. */
   if (__atomic_load_n(&r->reference.count, __ATOMIC_RELAXED) == INT_MAX)
      return EOVERFLOW;
   if (b->count == VIEW_LIMIT) {
      if (b->gallium_live_only)
         fprintf(stderr, "HRE_EGL29B_VIEW_CAPACITY count=%u live=%u limit=%u\n",
                 b->count, b->live, VIEW_LIMIT);
      return ENOSPC;
   }
   struct texture_view *v = b->alloc(b->alloc_user, sizeof(*v));
   if (!v)
      return ENOMEM;
   /* Resource references can be shared across separately serialized contexts.
    * A competing acquisition after the early check must not wrap this count. */
   error = acquire_backing(r);
   if (error) {
      b->release(b->alloc_user, v);
      return error;
   }
   memset(v, 0, sizeof(*v));
   v->base = *template;
   v->base.reference.count = 1;
   v->base.texture = NULL;
   v->base.context = &b->view_owner;
   v->backing = r;
   v->base.texture = v->backing;
   v->descriptor = v->base;
   memcpy(v->storage, storage, sizeof(storage));
   v->width = r->width0;
   v->height = r->height0;
   v->levels = r->last_level + 1u;
   v->next = b->views;
   b->views = v;
   ++b->count;
   ++b->live;
   *out = &v->base;
   return 0;
}
int
remesa_texture_view_destroy(struct remesa_texture_binding_bank *b,
                            struct pipe_sampler_view *view)
{
   if (!b || !view)
      return EINVAL;
   struct texture_view *v = find(b, view);
   if (!v || v->destroyed)
      return ESTALE;
   if (v->base.reference.count)
      return EBUSY;
   v->destroyed = true;
   remesa_resource_reference(&v->backing, NULL);
   v->base.texture = NULL;
   --b->live;
   if (b->gallium_live_only) {
      struct texture_view **link = &b->views;
      while (*link && *link != v)
         link = &(*link)->next;
      if (*link != v)
         return EPROTO;
      *link = v->next;
      --b->count;
      b->release(b->alloc_user, v);
   }
   free_closed(b);
   return 0;
}
static int
valid_view_with(struct remesa_texture_binding_bank *b, struct texture_view *v,
                remesa_texture_storage_query query,void *query_user,
                struct remesa_texture_storage *observed,bool refresh)
{
   if (!v || v->destroyed || v->base.reference.count <= 0)
      return ESTALE;
   if (v->base.texture != v->backing || v->base.context != &b->view_owner ||
       v->base.format != v->descriptor.format ||
       v->base.target != v->descriptor.target ||
       v->base.astc_decode_format != v->descriptor.astc_decode_format ||
       v->base.is_tex2d_from_buf != v->descriptor.is_tex2d_from_buf ||
       v->base.swizzle_r != v->descriptor.swizzle_r ||
       v->base.swizzle_g != v->descriptor.swizzle_g ||
       v->base.swizzle_b != v->descriptor.swizzle_b ||
       v->base.swizzle_a != v->descriptor.swizzle_a ||
       memcmp(&v->base.u, &v->descriptor.u, sizeof(v->base.u)))
      return ESTALE;
   struct remesa_texture_storage storage[REMESA_TEXTURE_STORAGE_LEVELS] = {0};
   int error = storage_valid_with(b,v->backing,query,query_user,storage);
   if (error)
      return error;
   if (v->base.texture->last_level + 1u != v->levels ||
       v->base.texture->width0 != v->width ||
       v->base.texture->height0 != v->height ||
       v->base.texture->format != v->base.format ||
       v->base.context != &b->view_owner)
      return ESTALE;
   for (unsigned level = 0; level < v->levels; level++) {
      const struct remesa_texture_storage *a = &storage[level],
                                          *z = &v->storage[level];
      /* Content changes do not invalidate a view of retained storage. They
       * invalidate immutable prepared descriptors, which capture the epoch. */
      if (a->resource_cookie != z->resource_cookie || a->bytes != z->bytes ||
          a->stride != z->stride || a->offset != z->offset ||
          a->width != z->width || a->height != z->height ||
          a->levels != z->levels || a->content_epoch < z->content_epoch)
         return ESTALE;
   }
   /* Refresh only content revisions after every immutable layout check has
    * succeeded. A view remains usable after upload, while a prepared
    * descriptor must observe the new revision at its next revalidation. */
   if(observed)memcpy(observed,storage,sizeof(storage));
   if(refresh)
      for (unsigned level = 0; level < v->levels; level++)
         v->storage[level].content_epoch = storage[level].content_epoch;
   return 0;
}
static int
valid_view(struct remesa_texture_binding_bank *b,struct texture_view *v)
{
   return valid_view_with(b,v,b->query,b->query_user,NULL,true);
}

static void
drop_view(struct remesa_texture_binding_bank *b, struct texture_view *v)
{
   if (v && !--v->base.reference.count)
      (void)remesa_texture_view_destroy(b, &v->base);
}
static bool
range(unsigned start, unsigned count)
{
   return start <= PIPE_MAX_SHADER_SAMPLER_VIEWS &&
          count <= PIPE_MAX_SHADER_SAMPLER_VIEWS - start;
}
int
remesa_texture_views_bind(struct remesa_texture_binding_bank *b, unsigned stage,
                          unsigned start, unsigned count, unsigned trailing,
                          struct pipe_sampler_view *const *views)
{
   if (!b || b->closed)
      return EINVAL;
   if (stage >= PIPE_SHADER_TYPES || !range(start, count) ||
       trailing > PIPE_MAX_SHADER_SAMPLER_VIEWS - start - count) {
      b->fault = true;
      return EINVAL;
   }
   int error = 0;
   for (unsigned i = 0; i < count + trailing; i++) {
      unsigned slot = start + i;
      struct pipe_sampler_view *src = i < count && views ? views[i] : NULL;
      struct texture_view *v = src ? find(b, src) : NULL;
      int bad = src ? valid_view(b, v) : 0;
      if (!bad && v && v->base.reference.count == INT_MAX)
         bad = EOVERFLOW;
      if (!bad && v)
         ++v->base.reference.count;
      struct texture_view *old = b->bound[stage][slot];
      b->bound[stage][slot] = bad ? NULL : v;
      b->invalid[stage][slot] = bad != 0;
      drop_view(b, old);
      if (bad)
         error = bad;
   }
   return error;
}
int
remesa_texture_draw_admit(struct remesa_texture_binding_bank *b)
{
   if (!b || b->closed || b->fault)
      return EINVAL;
   bool present = false;
   for (unsigned stage = 0; stage < PIPE_SHADER_TYPES; stage++)
      for (unsigned slot = 0; slot < PIPE_MAX_SHADER_SAMPLER_VIEWS; slot++) {
         if (b->invalid[stage][slot])
            return ESTALE;
         if (b->bound[stage][slot]) {
            int error = valid_view(b, b->bound[stage][slot]);
            if (error)
               return error;
            present = true;
         }
      }
   return present ? ENOTSUP : 0;
}
int
remesa_texture_view_storage(struct remesa_texture_binding_bank *b,
                            const struct pipe_sampler_view *view,
                            struct remesa_texture_storage *out)
{
   if (!b || !view || !out || b->closed)
      return EINVAL;
   struct texture_view *v = find(b, view);
   int error = valid_view(b, v);
   if (error)
      return error;
   *out = v->storage[v->descriptor.u.tex.first_level];
   return 0;
}
int
remesa_texture_view_level_storage(struct remesa_texture_binding_bank *b,
                                  const struct pipe_sampler_view *view,
                                  unsigned level,
                                  struct remesa_texture_storage *out)
{
   if (!b || !view || !out || b->closed)
      return EINVAL;
   struct texture_view *v = find(b, view);
   int error = valid_view(b, v);
   if (error)
      return error;
   if (level < v->descriptor.u.tex.first_level ||
       level > v->descriptor.u.tex.last_level)
      return EINVAL;
   *out = v->storage[level];
   return 0;
}
void
remesa_texture_binding_close(struct remesa_texture_binding_bank *b)
{
   if (!b || b->closed)
      return;
   /* Keep closed=false while dropping bindings so last-reference callbacks
    * cannot free the bank partway through this loop. */
   for (unsigned stage = 0; stage < PIPE_SHADER_TYPES; stage++)
      for (unsigned slot = 0; slot < PIPE_MAX_SHADER_SAMPLER_VIEWS; slot++) {
         struct texture_view *old = b->bound[stage][slot];
         b->bound[stage][slot] = NULL;
         drop_view(b, old);
      }
   b->closed = true;
   /* Late reference drops must not query the destroyed context. */
   b->query = NULL;
   b->query_user = NULL;
   free_closed(b);
}

int
remesa_texture_fragment0_view(struct remesa_texture_binding_bank *b,
                              const struct pipe_sampler_view **out)
{
   if (!b || !out || b->closed || b->fault)
      return EINVAL;
   for (unsigned stage = 0; stage < PIPE_SHADER_TYPES; stage++)
      for (unsigned slot = 0; slot < PIPE_MAX_SHADER_SAMPLER_VIEWS; slot++) {
         if (b->invalid[stage][slot])
            return ESTALE;
         if (b->bound[stage][slot] && (stage != PIPE_SHADER_FRAGMENT || slot))
            return ENOTSUP;
      }
   struct texture_view *view = b->bound[PIPE_SHADER_FRAGMENT][0];
   if (!view)
      return ENOENT;
   int error = valid_view(b, view);
   if (error)
      return error;
   /* The existing native callers assume independently qualified linear
    * TEX0 backing. A multi-level allocation is not that backing even
    * when the API view selects level zero. Metadata queries below remain
    * available for the future twiddled upload/descriptor path. */
   if (view->levels != 1)
      return ENOTSUP;
   *out = &view->base;
   return 0;
}

/* Presence only. valid_view() can indirectly allocate a lazy sample
 * shadow through the storage callback; never call it from a reject log. */
int
remesa_texture_fragment_presence(const struct remesa_texture_binding_bank *b,
                                unsigned slot, unsigned *format)
{
   if (!b || !format || b->closed || b->fault ||
       slot >= PIPE_MAX_SHADER_SAMPLER_VIEWS)
      return EINVAL;
   if (b->invalid[PIPE_SHADER_FRAGMENT][slot])
      return ESTALE;
   const struct texture_view *v = b->bound[PIPE_SHADER_FRAGMENT][slot];
   if (!v)
      return ENOENT;
   if (v->destroyed || v->base.reference.count <= 0)
      return ESTALE;
   *format = v->descriptor.format;
   return 0;
}

/* Borrow a validated FS view for diagnostics, never a launch admission. */
int
remesa_texture_fragment_view(struct remesa_texture_binding_bank *b,
                             unsigned slot,
                             const struct pipe_sampler_view **out)
{
   if (!b || !out || b->closed || b->fault ||
       slot >= PIPE_MAX_SHADER_SAMPLER_VIEWS)
      return EINVAL;
   for (unsigned st = 0; st < PIPE_SHADER_TYPES; st++)
      for (unsigned k = 0; k < PIPE_MAX_SHADER_SAMPLER_VIEWS; k++) {
         if (b->invalid[st][k])
            return ESTALE;
         if (b->bound[st][k] && st != PIPE_SHADER_FRAGMENT)
            return ENOTSUP;
      }
   struct texture_view *v = b->bound[PIPE_SHADER_FRAGMENT][slot];
   if (!v)
      return ENOENT;
   int e = valid_view(b, v);
   if (e)
      return e;
   if (v->levels != 1 && v->base.target!=PIPE_TEXTURE_CUBE)
      return ENOTSUP;
   *out = &v->base;
   return 0;
}


bool
remesa_texture_binding_output_valid(const struct remesa_texture_binding_bank *b,
                                    const void *out,size_t bytes)
{
   uintptr_t start=(uintptr_t)out;
   if(!b||!out||!bytes||bytes>UINTPTR_MAX-start||b->closed)return false;
   uintptr_t end=start+bytes;
#define INTERSECT(q) (start<(uintptr_t)(q)+sizeof(*(q)) && (uintptr_t)(q)<end)
   if(INTERSECT(b))return false;
   for(const struct texture_view *v=b->views;v;v=v->next){
      if(INTERSECT(v))return false;
      if(v->backing&&INTERSECT(v->backing))return false;
   }
#undef INTERSECT
   return true;
}
int
remesa_texture_fragment_capture(struct remesa_texture_binding_bank *b,unsigned slot,
                                  remesa_texture_storage_query peek,void *user,
                                  struct remesa_texture_binding_snapshot *out)
{
   if(!b||!out||!peek||b->closed||b->fault||slot>=PIPE_MAX_SHADER_SAMPLER_VIEWS||
      !remesa_texture_binding_output_valid(b,out,sizeof(*out)))
      return EINVAL;
   for(unsigned st=0;st<PIPE_SHADER_TYPES;st++)
      for(unsigned i=0;i<PIPE_MAX_SHADER_SAMPLER_VIEWS;i++){
         if(b->invalid[st][i])return ESTALE;
         if(b->bound[st][i]&&st!=PIPE_SHADER_FRAGMENT)return ENOTSUP;
      }
   struct texture_view *v=b->bound[PIPE_SHADER_FRAGMENT][slot];
   if(!v)return ENOENT;
   struct remesa_texture_binding_snapshot q={0};
   int e=valid_view_with(b,v,peek,user,q.level,false);
   if(e)return e;
   q.backing=v->backing;q.format=v->descriptor.format;q.target=v->descriptor.target;
   q.swizzle[0]=v->descriptor.swizzle_r;q.swizzle[1]=v->descriptor.swizzle_g;
   q.swizzle[2]=v->descriptor.swizzle_b;q.swizzle[3]=v->descriptor.swizzle_a;
   q.first_level=v->descriptor.u.tex.first_level;
   q.last_level=v->descriptor.u.tex.last_level;q.levels=v->levels;
   *out=q;
   return 0;
}
