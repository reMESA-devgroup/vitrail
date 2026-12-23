/* SPDX-License-Identifier: MIT */

#ifndef VITRAIL_MSVDX_FENCE_H
#define VITRAIL_MSVDX_FENCE_H

#include "vitrail_msvdx.h"

struct vitrail_msvdx_completion {
   bool terminal;
   int status;
};

/* Keep the borrowed fd open for the whole call
 * Zero means terminal and status tells whether the job failed
 * Keep the surface pinned if the query failed or timed out
 */
int vitrail_msvdx_check_fence(int fence_fd, int timeout_ms,
                              vitrail_msvdx_ioctl_fn ioctl_fn,
                              struct vitrail_msvdx_completion *completion);

#endif
