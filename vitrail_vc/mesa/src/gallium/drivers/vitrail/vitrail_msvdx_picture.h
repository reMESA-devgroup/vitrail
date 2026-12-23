/* SPDX-License-Identifier: MIT */

#ifndef VITRAIL_MSVDX_PICTURE_H
#define VITRAIL_MSVDX_PICTURE_H

#include "pipe/p_video_state.h"

struct remesa_va_h264_frame;

/* Initial path handles one slice and a single short-term reference */
int vitrail_msvdx_picture_prepare(
   const struct pipe_h264_picture_desc *picture, uint32_t target_id,
   const struct pipe_video_buffer *reference, uint32_t reference_id,
   const void *nal, size_t nal_size, struct remesa_va_h264_frame *out);

#endif
