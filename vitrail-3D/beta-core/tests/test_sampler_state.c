/* SPDX-License-Identifier: MIT */
#include "vitrail_sampler_state.h"
#include "pipe/p_state.h"
#include "compiler/shader_enums.h"
#include <assert.h>
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef NDEBUG
#error Tests require assertions
#endif
struct memory {
   unsigned calls, live, fail;
};
static void *
alloc(void *p, size_t n)
{
   struct memory *m = p;
   if (++m->calls == m->fail)
      return NULL;
   void *v = malloc(n);
   if (v)
      m->live++;
   return v;
}
static void
release(void *p, void *v)
{
   struct memory *m = p;
   assert(v && m->live);
   --m->live;
   free(v);
}
static struct pipe_sampler_state
nearest(void)
{
   struct pipe_sampler_state s = {0};
   s.wrap_s = s.wrap_t = s.wrap_r = PIPE_TEX_WRAP_CLAMP_TO_EDGE;
   s.min_mip_filter = PIPE_TEX_MIPFILTER_NONE;
   return s;
}
int
main(void)
{
   unsigned cases = 0;
   struct memory m = {0};
   struct remesa_sampler_bank *b =
      remesa_sampler_bank_create(alloc, release, &m);
   struct remesa_sampler_bank *other =
      remesa_sampler_bank_create(NULL, NULL, NULL);
   assert(b && other && m.live == 1);
   assert(!remesa_sampler_draw_admit(b));
   ++cases;
   struct pipe_sampler_state state = nearest();
   void *s = NULL, *foreign = NULL;
   assert(!remesa_sampler_create(b, &state, &s) && s);
   ++cases;
   assert(!remesa_sampler_create(other, &state, &foreign) && foreign);
   state.min_img_filter = PIPE_TEX_FILTER_LINEAR; /* ownership is immutable */
   void *binding[] = {s};
   assert(!remesa_sampler_bind(b, PIPE_SHADER_FRAGMENT, 0, 1, binding));
   assert(remesa_sampler_draw_admit(b) == ENOTSUP);
   ++cases;
   assert(!remesa_sampler_bind(b, PIPE_SHADER_FRAGMENT, 0, 1, NULL));
   assert(!remesa_sampler_draw_admit(b));
   ++cases;
   binding[0] = foreign;
   assert(remesa_sampler_bind(b, PIPE_SHADER_VERTEX, 7, 1, binding) == ESTALE);
   assert(remesa_sampler_draw_admit(b) == ESTALE);
   ++cases;
   assert(!remesa_sampler_bind(b, PIPE_SHADER_FRAGMENT, 7, 1, NULL));
   assert(remesa_sampler_draw_admit(b) == ESTALE);
   ++cases;
   assert(!remesa_sampler_bind(b, PIPE_SHADER_VERTEX, 7, 1, NULL));
   assert(!remesa_sampler_draw_admit(b));
   binding[0] = s;
   assert(!remesa_sampler_bind(b, PIPE_SHADER_FRAGMENT, 31, 1, binding));
   assert(!remesa_sampler_delete(b, s));
   assert(remesa_sampler_draw_admit(b) == ESTALE);
   ++cases;
   assert(remesa_sampler_delete(b, s) == ESTALE);
   ++cases;
   assert(!remesa_sampler_bind(b, PIPE_SHADER_FRAGMENT, 31, 1, NULL));
   assert(remesa_sampler_bind(b, PIPE_SHADER_FRAGMENT, 0, 1, binding) ==
          ESTALE);
   ++cases;
   assert(!remesa_sampler_bind(b, PIPE_SHADER_FRAGMENT, 0, 1, NULL));
   binding[0] = (void *)(uintptr_t)1;
   assert(remesa_sampler_bind(b, PIPE_SHADER_COMPUTE, 0, 1, binding) == ESTALE);
   ++cases;
   assert(!remesa_sampler_bind(b, PIPE_SHADER_COMPUTE, 0, 1, NULL));
   /* Mesa 25.2 rejected views retain their caller references. No GPU view or
    * completion is simulated here. Arbitrary pointer must not be inspected. */
   struct pipe_sampler_view view = {0};
   view.reference.count = 19;
   struct pipe_sampler_view *views[] = {&view, (void *)(uintptr_t)1};
   assert(remesa_sampler_views(b, PIPE_SHADER_FRAGMENT, 126, 2, 0, views) ==
          ENOTSUP);
   assert(view.reference.count == 19);
   assert(remesa_sampler_draw_admit(b) == ENOTSUP);
   ++cases;
   assert(!remesa_sampler_views(b, PIPE_SHADER_FRAGMENT, 126, 1, 1, NULL));
   assert(!remesa_sampler_draw_admit(b));
   ++cases;
   assert(!remesa_sampler_views(b, PIPE_SHADER_VERTEX, 128, 0, 0, NULL));
   ++cases;
   /* Unsupported descriptors never manufacture default state. */
   state = nearest();
   state.lod_bias = NAN;
   s = (void *)(uintptr_t)1;
   assert(remesa_sampler_create(b, &state, &s) == ENOTSUP && !s);
   ++cases;
   state = nearest();
   state.border_color.ui[3] = 1;
   assert(remesa_sampler_create(b, &state, &s) == ENOTSUP && !s);
   ++cases;
   state = nearest();
   state.compare_mode = 1;
   assert(remesa_sampler_create(b, &state, &s) == ENOTSUP && !s);
   ++cases;
   state = nearest();
   state.min_img_filter = PIPE_TEX_FILTER_LINEAR;
   void *linear_min = NULL, *linear_mag = NULL;
   assert(!remesa_sampler_create(b, &state, &linear_min) && linear_min);
   ++cases;
   state = nearest();
   state.mag_img_filter = PIPE_TEX_FILTER_LINEAR;
   assert(!remesa_sampler_create(b, &state, &linear_mag) && linear_mag);
   ++cases;
   /* Variant kit admission: min/mag LINEAR only; anisotropy stays refused. */
   state = nearest();
   state.max_anisotropy = 2;
   assert(remesa_sampler_create(b, &state, &s) == ENOTSUP && !s);
   ++cases;
   state = nearest();
   m.fail = m.calls + 1;
   assert(remesa_sampler_create(b, &state, &s) == ENOMEM && !s && m.live == 4);
   ++cases;
   m.fail = 0;
   for (unsigned i = 1; i < 1022; i++)
      assert(!remesa_sampler_create(b, &state, &s));
   assert(remesa_sampler_create(b, &state, &s) == ENOSPC && !s);
   ++cases;
   assert(remesa_sampler_bind(b, PIPE_SHADER_VERTEX, UINT32_MAX, 1, NULL) ==
          EINVAL);
   assert(remesa_sampler_draw_admit(b) == EINVAL);
   ++cases;
   assert(!remesa_sampler_bind(b, PIPE_SHADER_VERTEX, 0, 32, NULL));
   assert(remesa_sampler_draw_admit(b) == EINVAL);
   ++cases;
   remesa_sampler_bank_destroy(b);
   assert(!m.live);
   ++cases;
   remesa_sampler_bank_destroy(other);
   m = (struct memory){.fail = 1};
   assert(!remesa_sampler_bank_create(alloc, release, &m) && !m.live);
   ++cases;
   assert(!remesa_sampler_bank_create(alloc, NULL, &m));
   ++cases;
   b = remesa_sampler_bank_create(NULL, NULL, NULL);
   assert(b);
   assert(remesa_sampler_views(b, PIPE_SHADER_FRAGMENT, 127, 1, 1, NULL) ==
          EINVAL);
   assert(remesa_sampler_draw_admit(b) == EINVAL);
   ++cases;
   remesa_sampler_bank_destroy(b);
   /* Actual Mesa 25.2 GL defaults leave max_lod=1000 and LEQUAL in the CSO
    * when the application chooses GL_NEAREST and GL_CLAMP_TO_EDGE. These
    * inactive fields must not prevent creation of the supported host state. */
   b = remesa_sampler_bank_create(NULL, NULL, NULL);
   assert(b);
   state = nearest();
   state.max_lod = 1000.0f;
   state.compare_func = PIPE_FUNC_LEQUAL;
   assert(!remesa_sampler_create(b, &state, &s) && s);
   ++cases;
   binding[0] = s;
   assert(!remesa_sampler_bind(b, PIPE_SHADER_FRAGMENT, 0, 1, binding));
   assert(remesa_sampler_draw_admit(b) == ENOTSUP);
   ++cases;
   assert(!remesa_sampler_bind(b, PIPE_SHADER_FRAGMENT, 0, 1, NULL));
   assert(!remesa_sampler_delete(b, s) && !remesa_sampler_draw_admit(b));
   ++cases;
   state.max_lod = NAN;
   assert(remesa_sampler_create(b, &state, &s) == ENOTSUP && !s);
   ++cases;
   state.max_lod = INFINITY;
   assert(remesa_sampler_create(b, &state, &s) == ENOTSUP && !s);
   ++cases;
   state.max_lod = -1.0f;
   assert(remesa_sampler_create(b, &state, &s) == ENOTSUP && !s);
   ++cases;
   state.max_lod = 1000.0f;
   state.compare_mode = PIPE_TEX_COMPARE_R_TO_TEXTURE;
   assert(remesa_sampler_create(b, &state, &s) == ENOTSUP && !s);
   ++cases;
   remesa_sampler_bank_destroy(b);
   b = remesa_sampler_bank_create(NULL, NULL, NULL);
   assert(b);
   /* Metadata is retained, but no existing descriptor/submission accessor
    * may silently reinterpret it as a level-zero edge-clamped draw. */
   for (unsigned m = 0; m < 6; ++m) {
      if (!m)
         continue; /* Ordinary edge-clamp/no-mip is exercised above. */
      state = nearest();
      state.min_mip_filter = m / 2 == 0 ? PIPE_TEX_MIPFILTER_NONE :
                             m / 2 == 1 ? PIPE_TEX_MIPFILTER_NEAREST :
                                      PIPE_TEX_MIPFILTER_LINEAR;
      state.wrap_s = m % 2 ? PIPE_TEX_WRAP_CLAMP : PIPE_TEX_WRAP_CLAMP_TO_EDGE;
      state.min_img_filter = PIPE_TEX_FILTER_LINEAR;
      if (m / 2) {
         state.lod_bias = -0.5f;
         state.min_lod = 1.0f;
         state.max_lod = 3.0f;
      }
      assert(!remesa_sampler_create(b, &state, &s));
      binding[0] = s;
      assert(!remesa_sampler_bind(b, PIPE_SHADER_FRAGMENT, 0, 1, binding));
      struct pipe_sampler_state snapshot = {0};
      assert(remesa_sampler_fragment_snapshot(b, 0, &snapshot) == ENOTSUP);
      assert(remesa_sampler_fragment0_snapshot(b, &snapshot) == ENOTSUP);
      assert(remesa_sampler_draw_admit(b) == ENOTSUP);
      assert(!remesa_sampler_fragment_metadata_snapshot(b, 0, &snapshot));
      assert(snapshot.wrap_s == state.wrap_s &&
             snapshot.wrap_t == PIPE_TEX_WRAP_CLAMP_TO_EDGE &&
             snapshot.min_mip_filter == state.min_mip_filter &&
             snapshot.min_img_filter == PIPE_TEX_FILTER_LINEAR &&
             snapshot.mag_img_filter == PIPE_TEX_FILTER_NEAREST &&
             snapshot.lod_bias == state.lod_bias &&
             snapshot.min_lod == state.min_lod &&
             snapshot.max_lod == state.max_lod);
      assert(!remesa_sampler_delete(b, s));
      assert(remesa_sampler_fragment_metadata_snapshot(b, 0, &snapshot) == ESTALE);
      assert(!remesa_sampler_bind(b, PIPE_SHADER_FRAGMENT, 0, 1, NULL));
      ++cases;
   }
   assert(remesa_sampler_bind(b, PIPE_SHADER_TYPES, 0, 0, NULL) == EINVAL);
   assert(remesa_sampler_draw_admit(b) == EINVAL);
   ++cases;
   remesa_sampler_bank_destroy(b);
   printf(
      "sampler metadata ownership: %u cases PASS; no GPU sampling or completion\n",
      cases);
   return 0;
}
