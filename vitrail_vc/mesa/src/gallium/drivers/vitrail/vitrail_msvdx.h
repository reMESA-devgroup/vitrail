/* SPDX-License-Identifier: MIT */

#ifndef VITRAIL_MSVDX_H
#define VITRAIL_MSVDX_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum vitrail_msvdx_admission {
   VITRAIL_MSVDX_UNAVAILABLE,
   VITRAIL_MSVDX_TEST_ONLY,
   VITRAIL_MSVDX_QUALIFIED,
};

struct vitrail_msvdx_caps {
   enum vitrail_msvdx_admission admission;
   uint32_t max_width;
   uint32_t max_height;
   uint32_t max_slices;
};

typedef int (*vitrail_msvdx_ioctl_fn)(int fd, unsigned long request,
                                    void *arg);

/* A successful query is not a Gallium profile advertisement */
int vitrail_msvdx_query_caps(int fd, bool allow_test,
                            vitrail_msvdx_ioctl_fn ioctl_fn,
                            struct vitrail_msvdx_caps *caps);

/* Pack one complete Annex B slice from ordered Gallium bitstream fragments
 * Output contains the NAL header and payload, without the start code
 * Input buffers must not overlap the destination
 */
int vitrail_msvdx_pack_slice(unsigned count, const void *const *buffers,
                            const unsigned *sizes, void *dst,
                            size_t dst_size, size_t *written);

#endif
