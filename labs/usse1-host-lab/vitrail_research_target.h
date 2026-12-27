/* SPDX-License-Identifier: MIT
 * Separate, offline-only target selection for shared Vitrail host processing.
 * This is NOT a device match function, hardware capability, Mesa screen, or
 * native compiler. No target-specific executable bytes or hardware mappings.
 */
#ifndef VITRAIL_RESEARCH_TARGET_H
#define VITRAIL_RESEARCH_TARGET_H
#include "vitrail_offline_symbolic.h"
enum vitrail_research_target {
   VITRAIL_RESEARCH_PSB535_HOST_REFERENCE=1,
   VITRAIL_RESEARCH_USSE1_HOST_EXPERIMENT=2
};
enum vitrail_research_phase {
   VITRAIL_RESEARCH_HOST_SCALAR=1,
   VITRAIL_RESEARCH_NATIVE=2
};
struct vitrail_research_pair {
   enum vitrail_research_target target;
   struct vitrail_offline_pds_plan stage[2]; /* VS, FS; host only */
};
/* Lower original semantic IR using exact existing scalar host compiler,
 * with separate symbolic PDS blocks in one caller-provided namespace. Both
 * plans committed together or not at all. Target model cannot change the
 * host semantics; native request is always refused. */
int vitrail_research_compile_pair(enum vitrail_research_target,
                                  enum vitrail_research_phase,
                                  const struct remesa_shader_ir ir[2],
                                  const struct remesa_pds_block_request block[2],
                                  unsigned synthetic_bits,
                                  struct vitrail_research_pair *);
int vitrail_research_recheck_pair(enum vitrail_research_target,
                                  const struct remesa_shader_ir ir[2],
                                  const struct remesa_pds_block_request block[2],
                                  unsigned synthetic_bits,
                                  const struct vitrail_research_pair *);
/* Recognize exact canonical semantic position/TEX0 + texture2D pair.
 * No claim scalar compiler can lower it or R3 shader maps to this profile. */
int vitrail_research_texture_semantics(enum vitrail_research_target,
                                       const struct remesa_shader_ir ir[2],
                                       struct remesa_shader_vertex_layout *);
#endif
