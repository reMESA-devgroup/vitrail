/* SPDX-License-Identifier: MIT
 * CPU-only portability analysis. A width here is an explicitly synthetic
 * address-envelope parameter, NOT a hardware property or admission token.
 */
#ifndef VITRAIL_OFFLINE_SYMBOLIC_H
#define VITRAIL_OFFLINE_SYMBOLIC_H
#include "vitrail_pds.h"
#include "vitrail_hre_index.h"
struct vitrail_offline_pds_plan {
   unsigned synthetic_address_bits;
   struct remesa_pds_plan pds;
};
/* Use existing Vitrail symbolic PDS allocation and semantic validation.
 * Complete declared allocation must fit. Transactional output. */
int vitrail_offline_pds_prepare(const struct remesa_usse_program *,
                                const struct remesa_pds_block_request *,
                                unsigned synthetic_address_bits,
                                struct vitrail_offline_pds_plan *);
int vitrail_offline_pds_recheck(const struct remesa_usse_program *,
                                const struct remesa_pds_block_request *,
                                unsigned synthetic_address_bits,
                                const struct vitrail_offline_pds_plan *);
/* Actual Vitrail draw-local indexed vertex snapshot. No VDM packet or
 * vertex shader execution. Triangle list only; bounds are caller-provided
 * host vertex-count, not GPU capability. Output atomic even if old
 * index helper discovers an invalid final index. */
int vitrail_offline_triangles(const void *,size_t,unsigned,unsigned,int32_t,
                              uint32_t vertex_count,
                              struct remesa_hre_index_plan *);
#endif
