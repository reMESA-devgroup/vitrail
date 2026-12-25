/* SPDX-License-Identifier: MIT */
#include "vitrail_sampler_state.h"
#include "pipe/p_state.h"
#include "compiler/shader_enums.h"
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Keep tombstones until context teardown so a freed/reallocated pointer can
 * never accidentally become a live state. This bounded metadata registry is
 * not a second GPU resource registry. API entry is externally serialized. */
#define STATE_LIMIT 1024u
/* Mesa CSO sanitizes its 4096-entry cache after create_sampler_state.
 * Allow the transient entry and independently owned states, but bound
 * the LIVE registry rather than the number ever created. */
#define LIVE_STATE_LIMIT 8192u
#define STATE_BUCKETS 256u
static uintptr_t next_ticket = 1;
struct sampler {
   struct sampler *next;
   void *handle;
   struct pipe_sampler_state state;
   bool deleted;
};
struct remesa_sampler_bank {
   struct sampler *states[STATE_BUCKETS];
   unsigned count;
   struct sampler *bound[PIPE_SHADER_TYPES][PIPE_MAX_SAMPLERS];
   bool invalid[PIPE_SHADER_TYPES][PIPE_MAX_SAMPLERS];
   bool views[PIPE_SHADER_TYPES][PIPE_MAX_SHADER_SAMPLER_VIEWS];
   bool fault, gallium_live;
   remesa_sampler_alloc alloc;
   remesa_sampler_free release;
   void *opaque;
};
static void *
default_alloc(void *p, size_t n)
{
   (void)p;
   return calloc(1, n);
}
static void
default_free(void *p, void *v)
{
   (void)p;
   free(v);
}
struct remesa_sampler_bank *
remesa_sampler_bank_create(remesa_sampler_alloc a, remesa_sampler_free f,
                           void *p)
{
   if (!!a != !!f)
      return NULL;
   if (!a) {
      a = default_alloc;
      f = default_free;
   }
   struct remesa_sampler_bank *b = a(p, sizeof(*b));
   if (!b)
      return NULL;
   memset(b, 0, sizeof(*b));
   b->alloc = a;
   b->release = f;
   b->opaque = p;
   return b;
}
void
remesa_sampler_bank_destroy(struct remesa_sampler_bank *b)
{
   if (!b)
      return;
   for (unsigned bucket = 0; bucket < STATE_BUCKETS; ++bucket) {
      struct sampler *s = b->states[bucket];
      while (s) {
         struct sampler *next = s->next;
         b->release(b->opaque, s);
         s = next;
      }
   }
   b->release(b->opaque, b);
}
/* Gallium CSO handles are opaque and never dereferenced by the frontend.
 * Give each live object a process-wide, non-reused odd ticket. malloc-backed
 * strict handles are aligned, so foreign handles from either mode cannot
 * alias. On i386 exhaustion fails rather than wrapping to a stale ID. */
static void *
sampler_ticket(void)
{
   uintptr_t old = __atomic_load_n(&next_ticket, __ATOMIC_RELAXED);
   for (;;) {
      if (old > UINTPTR_MAX - 2u)
         return NULL;
      if (__atomic_compare_exchange_n(&next_ticket, &old, old + 2u, true,
                                      __ATOMIC_RELAXED, __ATOMIC_RELAXED))
         return (void *)old;
   }
}

int
remesa_sampler_bank_gallium_live(struct remesa_sampler_bank *b)
{
   if (!b || b->count || b->fault)
      return EINVAL;
   b->gallium_live = true;
   return 0;
}

static unsigned
state_bucket(const struct remesa_sampler_bank *b, const void *handle)
{
   /* The odd tickets advance by two; distribute their sequence across
    * buckets. Strict tombstones keep the old identity list untouched. */
   return b->gallium_live
      ? (unsigned)((uintptr_t)handle >> 1) & (STATE_BUCKETS - 1u) : 0;
}
static struct sampler *
lookup(struct remesa_sampler_bank *b, const void *v)
{
   for (struct sampler *s = b->states[state_bucket(b, v)]; s; s = s->next)
      if (s->handle == v)
         return s;
   return NULL;
}
static int
sampler_state_validate(const struct pipe_sampler_state *s, bool metadata)
{
   if (!s)
      return EINVAL;
   /* Legacy GL_CLAMP and edge clamp are distinct. Keep the full wrap
    * value for capture; only the existing native subset is encodable. */
   const unsigned wrap[] = {s->wrap_s, s->wrap_t, s->wrap_r};
   for (unsigned i = 0; i < 3; i++)
      if (wrap[i] != PIPE_TEX_WRAP_CLAMP_TO_EDGE &&
          wrap[i] != PIPE_TEX_WRAP_REPEAT &&
          !(metadata && wrap[i] == PIPE_TEX_WRAP_CLAMP))
         return ENOTSUP;
   if (s->min_mip_filter != PIPE_TEX_MIPFILTER_NONE &&
       !(metadata && (s->min_mip_filter == PIPE_TEX_MIPFILTER_NEAREST ||
                      s->min_mip_filter == PIPE_TEX_MIPFILTER_LINEAR)))
      return ENOTSUP;
   if ((s->min_img_filter != PIPE_TEX_FILTER_NEAREST &&
        s->min_img_filter != PIPE_TEX_FILTER_LINEAR) ||
       (s->mag_img_filter != PIPE_TEX_FILTER_NEAREST &&
        s->mag_img_filter != PIPE_TEX_FILTER_LINEAR) ||
       s->compare_mode ||
       s->unnormalized_coords || s->max_anisotropy > 1 ||
       s->seamless_cube_map || s->border_color_is_integer ||
       s->reduction_mode != PIPE_TEX_REDUCTION_WEIGHTED_AVERAGE || s->pad ||
       !isfinite(s->lod_bias) || !isfinite(s->min_lod) ||
       !isfinite(s->max_lod) || s->max_lod < s->min_lod ||
       ((!metadata || s->min_mip_filter == PIPE_TEX_MIPFILTER_NONE) &&
        (s->lod_bias != 0.0f || s->min_lod != 0.0f)) ||
       s->border_color_format != PIPE_FORMAT_NONE)
      return ENOTSUP;
   /* Mesa's GL sampler defaults retain LEQUAL even when comparison is off,
    * and max_lod=1000 even after selecting non-mipmapped NEAREST. Neither
    * affects this subset: comparison is disabled and both image filters
    * select the view's first level. Preserve the supplied state without
    * inventing hardware fields or admitting sampling. */
   for (unsigned i = 0; i < 4; i++)
      if (s->border_color.ui[i])
         return ENOTSUP;
   return 0;
}
int
remesa_sampler_state_validate(const struct pipe_sampler_state *s)
{
   return sampler_state_validate(s, false);
}
int
remesa_sampler_create(struct remesa_sampler_bank *b,
                      const struct pipe_sampler_state *state, void **out)
{
   if (out)
      *out = NULL;
   if (!b || !out)
      return EINVAL;
   int error = sampler_state_validate(state, true);
   if (error)
      return error;
   if (b->count >= (b->gallium_live ? LIVE_STATE_LIMIT : STATE_LIMIT))
      return ENOSPC;
   struct sampler *s = b->alloc(b->opaque, sizeof(*s));
   if (!s)
      return ENOMEM;
   memset(s, 0, sizeof(*s));
   s->handle = b->gallium_live ? sampler_ticket() : (void *)s;
   if (!s->handle) {
      b->release(b->opaque, s);
      return EOVERFLOW;
   }
   s->state = *state;
   unsigned bucket = state_bucket(b, s->handle);
   s->next = b->states[bucket];
   b->states[bucket] = s;
   b->count++;
   *out = s->handle;
   return 0;
}
int
remesa_sampler_delete(struct remesa_sampler_bank *b, void *v)
{
   if (!b || !v)
      return EINVAL;
   struct sampler *s = lookup(b, v);
   if (!s || s->deleted)
      return ESTALE;
   if (!b->gallium_live) {
      s->deleted = true;
      return 0;
   }
   /* A deleted CSO must not be observed through any still-bound slot.
    * Leave those slots invalid until explicitly rebound; no backend fence
    * or retained texture BO is owned by this host state allocation. */
   for (unsigned stage = 0; stage < PIPE_SHADER_TYPES; stage++)
      for (unsigned slot = 0; slot < PIPE_MAX_SAMPLERS; slot++)
         if (b->bound[stage][slot] == s) {
            b->bound[stage][slot] = NULL;
            b->invalid[stage][slot] = true;
         }
   struct sampler **link = &b->states[state_bucket(b, v)];
   while (*link != s)
      link = &(*link)->next;
   *link = s->next;
   --b->count;
   b->release(b->opaque, s);
   return 0;
}
static bool
range(unsigned start, unsigned count, unsigned max)
{
   return start <= max && count <= max - start;
}
int
remesa_sampler_bind(struct remesa_sampler_bank *b, unsigned stage,
                    unsigned start, unsigned count, void *const *states)
{
   if (!b)
      return EINVAL;
   if (stage >= PIPE_SHADER_TYPES || !range(start, count, PIPE_MAX_SAMPLERS)) {
      b->fault = true;
      return EINVAL;
   }
   int error = 0;
   for (unsigned i = 0; i < count; i++) {
      void *v = states ? states[i] : NULL;
      struct sampler *s = v ? lookup(b, v) : NULL;
      bool bad = v && (!s || s->deleted);
      b->bound[stage][start + i] = bad ? NULL : s;
      b->invalid[stage][start + i] = bad;
      if (bad)
         error = ESTALE;
   }
   return error;
}
int
remesa_sampler_views(struct remesa_sampler_bank *b, unsigned stage,
                     unsigned start, unsigned count, unsigned trailing,
                     struct pipe_sampler_view *const *views)
{
   if (!b)
      return EINVAL;
   if (stage >= PIPE_SHADER_TYPES ||
       !range(start, count, PIPE_MAX_SHADER_SAMPLER_VIEWS) ||
       trailing > PIPE_MAX_SHADER_SAMPLER_VIEWS - start - count) {
      b->fault = true;
      return EINVAL;
   }
   int error = 0;
   for (unsigned i = 0; i < count; i++) {
      bool present = views && views[i];
      b->views[stage][start + i] = present;
      if (present)
         error = ENOTSUP;
   }
   for (unsigned i = 0; i < trailing; i++)
      b->views[stage][start + count + i] = false;
   return error;
}
int
remesa_sampler_draw_admit(const struct remesa_sampler_bank *b)
{
   if (!b || b->fault)
      return EINVAL;
   for (unsigned stage = 0; stage < PIPE_SHADER_TYPES; stage++) {
      for (unsigned i = 0; i < PIPE_MAX_SAMPLERS; i++) {
         if (b->invalid[stage][i] ||
             (b->bound[stage][i] && b->bound[stage][i]->deleted))
            return ESTALE;
         if (b->bound[stage][i])
            return ENOTSUP;
      }
      for (unsigned i = 0; i < PIPE_MAX_SHADER_SAMPLER_VIEWS; i++)
         if (b->views[stage][i])
            return ENOTSUP;
   }
   return 0;
}

int
remesa_sampler_fragment0_snapshot(const struct remesa_sampler_bank *b,
                                  struct pipe_sampler_state *out)
{
   if (!b || !out || b->fault)
      return EINVAL;
   for (unsigned stage = 0; stage < PIPE_SHADER_TYPES; stage++) {
      for (unsigned slot = 0; slot < PIPE_MAX_SAMPLERS; slot++) {
         const struct sampler *state = b->bound[stage][slot];
         if (b->invalid[stage][slot] || (state && state->deleted))
            return ESTALE;
         if (state && (stage != PIPE_SHADER_FRAGMENT || slot))
            return ENOTSUP;
      }
      for (unsigned slot = 0; slot < PIPE_MAX_SHADER_SAMPLER_VIEWS; slot++)
         if (b->views[stage][slot])
            return ENOTSUP;
   }
   const struct sampler *state = b->bound[PIPE_SHADER_FRAGMENT][0];
   if (!state)
      return ENOENT;
   int error = remesa_sampler_state_validate(&state->state);
   if (error)
      return error;
   *out = state->state;
   return 0;
}

static int
sampler_fragment_snapshot(const struct remesa_sampler_bank *b,
                                 unsigned slot, struct pipe_sampler_state *out,
                           bool metadata)
{
   if (!b || !out || b->fault || slot >= PIPE_MAX_SAMPLERS)
      return EINVAL;
   for (unsigned st = 0; st < PIPE_SHADER_TYPES; st++) {
      for (unsigned k = 0; k < PIPE_MAX_SAMPLERS; k++) {
         const struct sampler *a = b->bound[st][k];
         if (b->invalid[st][k] || (a && a->deleted))
            return ESTALE;
         if (a && st != PIPE_SHADER_FRAGMENT)
            return ENOTSUP;
      }
      for (unsigned k = 0; k < PIPE_MAX_SHADER_SAMPLER_VIEWS; k++)
         if (b->views[st][k])
            return ENOTSUP;
   }
   const struct sampler *a = b->bound[PIPE_SHADER_FRAGMENT][slot];
   if (!a)
      return ENOENT;
   int e = sampler_state_validate(&a->state, metadata);
   if (e)
      return e;
   *out = a->state;
   return 0;
}

int
remesa_sampler_fragment_snapshot(const struct remesa_sampler_bank *b,
                                 unsigned slot, struct pipe_sampler_state *out)
{
   return sampler_fragment_snapshot(b, slot, out, false);
}

int
remesa_sampler_fragment_metadata_snapshot(const struct remesa_sampler_bank *b,
                                          unsigned slot,
                                          struct pipe_sampler_state *out)
{
   return sampler_fragment_snapshot(b, slot, out, true);
}
