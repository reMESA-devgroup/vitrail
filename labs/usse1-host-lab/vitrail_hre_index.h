/* SPDX-License-Identifier: MIT */
#ifndef REMESA_HRE_INDEX_H
#define REMESA_HRE_INDEX_H
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#define REMESA_HRE_INDEX_LIMIT  768u
#define REMESA_HRE_VERTEX_CACHE 64u
/* Bounded per-draw plan, independent of the lifetime of a mapped index BO. */
struct remesa_hre_index_plan {
   uint32_t id[REMESA_HRE_INDEX_LIMIT], min, max;
};
static inline int
remesa_hre_index_plan(const void *data, size_t bytes, unsigned width,
                      unsigned count, int32_t bias, bool bounds, uint32_t low,
                      uint32_t high, struct remesa_hre_index_plan *out)
{
   if (!data || !out || !count || count > REMESA_HRE_INDEX_LIMIT ||
       (width != 1 && width != 2 && width != 4) || count > bytes / width ||
       (size_t)count * width > UINTPTR_MAX - (uintptr_t)data ||
       (bounds && low > high))
      return EINVAL;
   const unsigned char *p = data;
   uint32_t lo = UINT32_MAX, hi = 0;
   for (unsigned i = 0; i < count; i++) {
      uint32_t raw;
      if (width == 1)
         raw = p[i];
      else if (width == 2) {
         uint16_t v;
         memcpy(&v, p + 2 * i, 2);
         raw = v;
      } else
         memcpy(&raw, p + 4 * i, 4);
      if (bounds && (raw < low || raw > high))
         return EINVAL;
      int64_t id = (int64_t)raw + bias;
      if (id < 0 || id > UINT32_MAX)
         return EINVAL;
      out->id[i] = (uint32_t)id;
      if ((uint32_t)id < lo)
         lo = (uint32_t)id;
      if ((uint32_t)id > hi)
         hi = (uint32_t)id;
   }
   out->min = lo;
   out->max = hi;
   return 0;
}
/* Gallium buffer map uses signed int coordinates. Avoid overflow even for
 * malicious 32-bit indices or strides, and validate before any shader work. */
static inline int
remesa_hre_vertex_span(uint64_t base, uint32_t stride, uint32_t lo, uint32_t hi,
                       size_t bytes, uint32_t *start, uint32_t *length)
{
   if (!start || !length || !stride || lo > hi || base > INT32_MAX - 8 ||
       hi > ((uint64_t)INT32_MAX - 8 - base) / stride)
      return EINVAL;
   uint64_t first = base + (uint64_t)lo * stride;
   uint64_t end = base + (uint64_t)hi * stride + 8;
   if (end > bytes)
      return EINVAL;
   *start = (uint32_t)first;
   *length = (uint32_t)(end - first);
   return 0;
}
/* Direct-mapped draw-local cache: a collision is only a miss. No reuse across
 * draws, shader binds, viewport changes, constant updates or buffer maps. */
struct remesa_hre_vertex_key {
   uint32_t id;
   bool valid;
};
static inline unsigned
remesa_hre_vertex_slot(uint32_t id)
{
   return id & (REMESA_HRE_VERTEX_CACHE - 1);
}
static inline bool
remesa_hre_vertex_hit(const struct remesa_hre_vertex_key *key, uint32_t id)
{
   return key->valid && key->id == id;
}
#endif
