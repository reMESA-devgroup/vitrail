/* SPDX-License-Identifier: GPL-2.0-only */
#include "vitrail_historical_ta.h"
#include <errno.h>
#include <stdint.h>

#define TA_PARAMETER_ALIGNMENT UINT32_C(0x00100000)
#define TA_COOKIE_WORDS UINT32_C(16)
#define TA_LOAD_FLAGS UINT32_C(0x1f)

int
vitrail_historical_ta_plan(uint32_t pages, uint32_t page_bytes,
                           struct vitrail_historical_ta_plan *out)
{
   if (!out || !pages || !page_bytes ||
       (page_bytes & (page_bytes-1u)) ||
       page_bytes > TA_PARAMETER_ALIGNMENT)
      return EINVAL;
   uint64_t bytes = (uint64_t)pages * page_bytes;
   if (bytes > UINT32_MAX)
      return ERANGE;
   *out = (struct vitrail_historical_ta_plan){
      .pages=pages,.page_bytes=page_bytes,
      .hw_data_bytes=(uint32_t)bytes,.parameter_bytes=(uint32_t)bytes,
      .parameter_alignment=TA_PARAMETER_ALIGNMENT,
      .opaque_cookie_words=TA_COOKIE_WORDS,
   };
   return 0;
}

int
vitrail_historical_ta_binding_check(const struct vitrail_historical_ta_plan *p,
                                    struct vitrail_historical_ta_binding b)
{
   if (!p)
      return EINVAL;
   struct vitrail_historical_ta_plan expected;
   int e = vitrail_historical_ta_plan(p->pages,p->page_bytes,&expected);
   if (e)
      return e;
   if (p->hw_data_bytes!=expected.hw_data_bytes ||
       p->parameter_bytes!=expected.parameter_bytes ||
       p->parameter_alignment!=expected.parameter_alignment ||
       p->opaque_cookie_words!=expected.opaque_cookie_words)
      return EINVAL;
   if (b.parameter_offset % p->parameter_alignment ||
       b.table_offset % p->page_bytes)
      return EINVAL;
   if ((uint64_t)b.parameter_offset + p->parameter_bytes > UINT64_C(0x100000000) ||
       (uint64_t)b.table_offset + p->hw_data_bytes > UINT64_C(0x100000000))
      return ERANGE;
   /* Offsets may refer to different historical memory domains. This
    * arithmetic predicate makes no claim about allocation ownership or
    * distinct physical pages; those must be established separately. */
   return 0;
}

uint32_t
vitrail_historical_ta_load_flags(struct vitrail_historical_ta_binding prev,
                                struct vitrail_historical_ta_binding current,
                                bool have_previous, bool force)
{
   if (!have_previous || force ||
       prev.parameter_offset!=current.parameter_offset ||
       prev.table_offset!=current.table_offset)
      return TA_LOAD_FLAGS;
   return 0;
}
