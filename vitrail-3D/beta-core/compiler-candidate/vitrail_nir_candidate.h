/* SPDX-License-Identifier: MIT */
#ifndef VITRAIL_NIR_CANDIDATE_H
#define VITRAIL_NIR_CANDIDATE_H
#include <stdbool.h>
struct nir_shader;

/* Normalize a private candidate clone with public Mesa NIR APIs.
 * Returns whether the IR changed, NOT whether it is executable on SGX.
 * slot_limit is a software mapping bound supplied by the caller, not an
 * advertised GPU limit. The caller retains full native admission checks.
 */
bool vitrail_nir_normalize_candidate(struct nir_shader *shader,
                                     unsigned slot_limit);
#endif
