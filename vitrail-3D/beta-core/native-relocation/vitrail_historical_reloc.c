/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Original Vitrail arithmetic implementation of the historical
 * GPLv2 Poulsbo relocation mechanism, with deliberately stricter bounds.
 * Historical ABI and source attribution are in the header and README.
 */
#include "vitrail_historical_reloc.h"
#include <errno.h>
#include <stdint.h>

#define PDS_FIRST UINT64_C(0x20000000)
#define PDS_LIMIT UINT64_C(0x40000000)
#define USE_SPAN  UINT64_C(0x00080000)

static int
range_start(struct vitrail_reloc_range b, uint64_t offset,
            uint64_t extent, uint64_t *addr)
{
   if (!extent || offset >= b.bytes || extent > b.bytes - offset)
      return EINVAL;
   if (b.gpu_va > UINT32_MAX || b.bytes > UINT64_C(0x100000000) - b.gpu_va)
      return ERANGE;
   *addr = b.gpu_va + offset;
   return 0;
}

int
vitrail_historical_pds_relative(struct vitrail_reloc_range b,
                                uint64_t offset, uint64_t extent,
                                uint32_t *relative)
{
   if (!relative)
      return EINVAL;
   uint64_t addr;
   int e = range_start(b, offset, extent, &addr);
   if (e)
      return e;
   if (addr < PDS_FIRST || addr >= PDS_LIMIT ||
       extent > PDS_LIMIT - addr)
      return ERANGE;
   *relative = (uint32_t)(addr - PDS_FIRST);
   return 0;
}

int
vitrail_historical_use_window(struct vitrail_reloc_range b,
                               uint64_t offset, uint64_t extent,
                               enum vitrail_reloc_master master,
                               struct vitrail_use_window *window)
{
   if (!window)
      return EINVAL;
   if (master != VITRAIL_RELOC_VERTEX &&
       master != VITRAIL_RELOC_PIXEL)
      return EPERM;
   uint64_t addr;
   int e = range_start(b, offset, extent, &addr);
   if (e)
      return e;
   const uint64_t base = addr & ~(USE_SPAN - 1);
   const uint64_t relative = addr - base;
   /* Historical reusable-bank predicate has a strict upper endpoint.
    * This picks a candidate base only, not an actual usable register. */
   if (extent >= USE_SPAN - relative)
      return ERANGE;
   *window = (struct vitrail_use_window){
      .base = (uint32_t)base, .offset = (uint32_t)relative,
   };
   return 0;
}

int
vitrail_historical_reloc_word(uint32_t value, uint32_t packed_shifts,
                              uint32_t mask, uint32_t background,
                              uint32_t *word)
{
   if (!word || !mask)
      return EINVAL;
   const unsigned left = packed_shifts & UINT32_C(0xffff);
   const unsigned right = packed_shifts >> 16;
   if (left > 31 || right > 31)
      return ERANGE;
   const uint64_t scale = UINT64_C(1) << right;
   if ((uint64_t)value % scale)
      return ERANGE;
   const uint64_t shifted = ((uint64_t)value / scale) << left;
   /* Refuse lost bits instead of silently truncating a field. */
   if (shifted > UINT32_MAX || (shifted & ~(uint64_t)mask))
      return ERANGE;
   *word = (background & ~mask) | (uint32_t)shifted;
   return 0;
}
