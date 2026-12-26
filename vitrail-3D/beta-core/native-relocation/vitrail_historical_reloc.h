/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Original Vitrail checked relocation arithmetic.
 * Historical ABI facts: Intel Corporation (2007), psb_sgx.c,
 * psb_drv.h, psb_drm.h, psb_regman.c; psb_reg.h additionally credits
 * Imagination Technologies Limited (2005-2007).
 * See README.md for pinned GPL-2.0-only source references.
 */
#ifndef VITRAIL_HISTORICAL_RELOC_H
#define VITRAIL_HISTORICAL_RELOC_H
#include <stdint.h>

enum vitrail_reloc_master {
   VITRAIL_RELOC_VERTEX = 0,
   VITRAIL_RELOC_PIXEL = 1,
};

/* Address arithmetic only. The caller owns buffer and bank lifetime.
 * No MMIO, allocation, privileged data master, or command submission.
 * All output parameters remain unmodified on failure. */
struct vitrail_reloc_range {
   uint64_t gpu_va;
   uint64_t bytes;
};
struct vitrail_use_window {
   uint32_t base;
   uint32_t offset;
};
int vitrail_historical_pds_relative(struct vitrail_reloc_range buffer,
                                    uint64_t offset, uint64_t extent,
                                    uint32_t *relative);
int vitrail_historical_use_window(struct vitrail_reloc_range buffer,
                                   uint64_t offset, uint64_t extent,
                                   enum vitrail_reloc_master master,
                                   struct vitrail_use_window *window);
int vitrail_historical_reloc_word(uint32_t value, uint32_t packed_shifts,
                                  uint32_t mask, uint32_t background,
                                  uint32_t *word);
#endif
