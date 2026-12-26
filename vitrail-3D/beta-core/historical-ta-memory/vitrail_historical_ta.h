/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Original Vitrail host-only TA allocation contract.
 * Historical ABI facts: Intel Corporation (2007), psb_scene.c,
 * psb_scene.h, psb_xhw.c and psb_drm.h; psb_reg.h additionally
 * credits Imagination Technologies Limited (2005-2007).
 * See README.md and COPYING.
 */
#ifndef VITRAIL_HISTORICAL_TA_H
#define VITRAIL_HISTORICAL_TA_H
#include <stdbool.h>
#include <stdint.h>

struct vitrail_historical_ta_plan {
   uint32_t pages, page_bytes;
   uint32_t hw_data_bytes, parameter_bytes;
   uint32_t parameter_alignment;
   uint32_t opaque_cookie_words;
};
struct vitrail_historical_ta_binding {
   uint32_t parameter_offset, table_offset;
};

/* Checked software-only planning. Does not produce opaque hardware cookie,
 * initialize DPM metadata, clear allocations, signal fences or submit. */
int vitrail_historical_ta_plan(uint32_t pages, uint32_t page_bytes,
                               struct vitrail_historical_ta_plan *out);
int vitrail_historical_ta_binding_check(const struct vitrail_historical_ta_plan *p,
                                        struct vitrail_historical_ta_binding b);

/* A historical reload trigger after successful buffer validation.
 * Return the historical provider's flag word if reloading is required.
 * This does NOT establish safe reuse, identity, or retirement. */
uint32_t vitrail_historical_ta_load_flags(
   struct vitrail_historical_ta_binding previous,
   struct vitrail_historical_ta_binding current, bool have_previous, bool force);
#endif
