/* SPDX-License-Identifier: MIT
 * R143: full shared BGRA color fill scope only. Generic resource ownership,
 * bounds, mapping and retirement checks remain at the existing callback.
 */
#ifndef VITRAIL_SHARED_BGRA_FILL_GATE_H
#define VITRAIL_SHARED_BGRA_FILL_GATE_H
#include <stdbool.h>
struct remesa_bgra_fill_gate {
   bool opt_in, native_required, native_mode4, linked_storage;
   bool bgra, nonopaque, shared, writable, private_z24x8, depth_idle,
        distinct_bo, same_extent;
};
static inline bool
remesa_bgra_fill_admitted(const struct remesa_bgra_fill_gate *g)
{
   return g && g->opt_in && g->native_required && g->native_mode4 &&
          g->linked_storage && g->bgra && g->nonopaque && g->shared &&
          g->writable && g->private_z24x8 && g->depth_idle &&
          g->distinct_bo && g->same_extent;
}
#endif
