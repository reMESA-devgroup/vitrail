/* SPDX-License-Identifier: MIT */
#ifndef REMESA_HRE_UNIFORM_SPAN_H
#define REMESA_HRE_UNIFORM_SPAN_H
#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#define REMESA_HRE_VS_UNIFORM_BYTES 1024u
#define REMESA_HRE_FS_UNIFORM_BYTES 128u
/* Lowered load_uniform addresses vec4 slots in this existing NIR path.
 * Distinct from the physical PDS coefficient layout; no GPU PA/SA claim. */
static inline int
remesa_hre_uniform_span(size_t capacity, size_t available, uint32_t base,
                        uint32_t range, uint32_t offset, uint32_t lanes,
                        size_t *pos)
{
   if (!pos || !lanes || lanes > 4 || available > capacity || !range ||
       capacity % 16)
      return EINVAL;
   size_t slots = capacity / 16;
   if (base >= slots || range > slots - base || offset >= range)
      return ERANGE;
   size_t start = ((size_t)base + offset) * 16;
   if (start > available || lanes * 4u > available - start)
      return ERANGE;
   *pos = start;
   return 0;
}
#endif
