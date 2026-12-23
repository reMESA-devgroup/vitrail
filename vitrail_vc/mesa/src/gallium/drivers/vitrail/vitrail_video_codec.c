/* SPDX-License-Identifier: MIT */

#include "vitrail_video_codec.h"
#include "vitrail_msvdx.h"

#include <errno.h>
#include <stdlib.h>

struct vitrail_video_codec {
   struct pipe_video_codec base;
   struct vitrail_video_backend backend;
   void *priv;
   struct pipe_video_buffer *target;
   struct pipe_picture_desc *picture;
   size_t nal_size;
   int error;
   uint8_t nal[UINT16_MAX];
};

static bool
is_baseline(enum pipe_video_profile profile)
{
   return profile == PIPE_VIDEO_PROFILE_MPEG4_AVC_BASELINE ||
          profile == PIPE_VIDEO_PROFILE_MPEG4_AVC_CONSTRAINED_BASELINE;
}

static void
vitrail_codec_begin(struct pipe_video_codec *codec,
                    struct pipe_video_buffer *target,
                    struct pipe_picture_desc *picture)
{
   struct vitrail_video_codec *dec = (struct vitrail_video_codec *)codec;

   /* A new begin discards an unsubmitted picture */
   dec->error = 0;
   dec->nal_size = 0;
   dec->target = target;
   dec->picture = picture;
   if (!target || !picture || !is_baseline(picture->profile))
      dec->error = -EINVAL;
   else if (picture->protected_playback || picture->cenc || picture->in_fence)
      dec->error = -EOPNOTSUPP;
}

static void
vitrail_codec_decode(struct pipe_video_codec *codec,
                     struct pipe_video_buffer *target,
                     struct pipe_picture_desc *picture,
                     unsigned count, const void *const *buffers,
                     const unsigned *sizes)
{
   struct vitrail_video_codec *dec = (struct vitrail_video_codec *)codec;
   if (dec->error)
      return;
   if (target != dec->target || picture != dec->picture || !picture ||
       dec->nal_size) {
      dec->error = -EINVAL;
      return;
   }

   dec->error = vitrail_msvdx_pack_slice(count, buffers, sizes, dec->nal,
                                        sizeof(dec->nal), &dec->nal_size);
}

/* VA counts the NAL header but not the prevention bytes */
static size_t
nal_header_bits(const uint8_t *nal, size_t size)
{
   unsigned zeros = 0;
   size_t bytes = 1;

   for (size_t i = 1; i < size; i++) {
      uint8_t value = nal[i];
      if (value == 3 && zeros == 2) {
         if (i + 1 >= size || nal[i + 1] > 3)
            return 0;
         zeros = 0;
         continue;
      }
      zeros = value == 0 ? (zeros < 2 ? zeros + 1 : 2) : 0;
      bytes++;
   }
   return bytes * 8;
}

static int
vitrail_codec_end(struct pipe_video_codec *codec,
                  struct pipe_video_buffer *target,
                  struct pipe_picture_desc *picture)
{
   struct vitrail_video_codec *dec = (struct vitrail_video_codec *)codec;
   int ret = dec->error;

   if (!ret && (target != dec->target || picture != dec->picture ||
                !target || !picture || !dec->nal_size))
      ret = -EINVAL;

   if (!ret) {
      const struct pipe_h264_picture_desc *h264 =
         (const struct pipe_h264_picture_desc *)picture;

      /* Only submit the single-slice path we can describe */
      if (!h264->pps || !h264->pps->sps || h264->field_pic_flag ||
          h264->slice_count != 1 || !h264->slice_parameter.slice_info_present ||
          h264->slice_parameter.slice_header_invalid ||
          !h264->slice_parameter.header[0].present ||
          h264->slice_parameter.slice_data_offset[0] ||
          h264->slice_parameter.slice_data_size[0] != dec->nal_size ||
          h264->slice_parameter.header[0].first_mb ||
          h264->slice_parameter.header[0].data_bit_offset >=
             nal_header_bits(dec->nal, dec->nal_size) ||
          h264->pps->entropy_coding_mode_flag || h264->pps->weighted_pred_flag)
         ret = -EOPNOTSUPP;
      else
         ret = dec->backend.submit_and_wait(dec->priv, target, h264, dec->nal,
                                            dec->nal_size);
   }

   dec->target = NULL;
   dec->picture = NULL;
   dec->nal_size = 0;
   dec->error = 0;
   return ret;
}

static void
vitrail_codec_flush(struct pipe_video_codec *codec)
{
   struct vitrail_video_codec *dec = (struct vitrail_video_codec *)codec;
   dec->backend.flush(dec->priv);
}

static void
vitrail_codec_destroy(struct pipe_video_codec *codec)
{
   struct vitrail_video_codec *dec = (struct vitrail_video_codec *)codec;

   vitrail_codec_flush(codec);
   if (dec->backend.destroy)
      dec->backend.destroy(dec->priv);
   free(codec);
}

struct pipe_video_codec *
vitrail_video_codec_create(const struct pipe_video_codec *templ,
                           const struct vitrail_video_backend *backend,
                           void *priv)
{
   if (!templ || !backend || !backend->submit_and_wait || !backend->flush ||
       !is_baseline(templ->profile) ||
       templ->entrypoint != PIPE_VIDEO_ENTRYPOINT_BITSTREAM)
      return NULL;

   struct vitrail_video_codec *dec = calloc(1, sizeof(*dec));
   if (!dec)
      return NULL;

   dec->backend = *backend;
   dec->priv = priv;
   dec->base = (struct pipe_video_codec) {
      .context = templ->context,
      .profile = templ->profile,
      .level = templ->level,
      .entrypoint = templ->entrypoint,
      .chroma_format = templ->chroma_format,
      .width = templ->width,
      .height = templ->height,
      .max_references = templ->max_references,
      .destroy = vitrail_codec_destroy,
      .begin_frame = vitrail_codec_begin,
      .decode_bitstream = vitrail_codec_decode,
      .end_frame = vitrail_codec_end,
      .flush = vitrail_codec_flush,
   };
   return &dec->base;
}
