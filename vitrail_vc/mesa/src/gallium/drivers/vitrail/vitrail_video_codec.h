/* SPDX-License-Identifier: MIT */

#ifndef VITRAIL_VIDEO_CODEC_H
#define VITRAIL_VIDEO_CODEC_H

#include "pipe/p_video_codec.h"

struct vitrail_video_backend {
   /* Consume the NAL and wait for retirement before reporting success
    * Do not publish a Gallium fence from this synchronous path
    */
   int (*submit_and_wait)(void *priv, struct pipe_video_buffer *target,
                 const struct pipe_h264_picture_desc *picture,
                 const void *nal, size_t nal_size);
   void (*flush)(void *priv);
   void (*destroy)(void *priv);
};

struct pipe_video_codec *
vitrail_video_codec_create(const struct pipe_video_codec *templ,
                           const struct vitrail_video_backend *backend,
                           void *priv);

#endif
