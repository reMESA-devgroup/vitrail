/* SPDX-License-Identifier: MIT */

#include "vitrail_msvdx_picture.h"
#include "remesa_vaapi_h264_frame.h"

#include <errno.h>
#include <string.h>

static VAPictureH264
invalid_picture(void)
{
   return (VAPictureH264) {
      .picture_id = VA_INVALID_SURFACE,
      .flags = VA_PICTURE_H264_INVALID,
   };
}

int
vitrail_msvdx_picture_prepare(
   const struct pipe_h264_picture_desc *picture, uint32_t target_id,
   const struct pipe_video_buffer *reference, uint32_t reference_id,
   const void *nal, size_t nal_size, struct remesa_va_h264_frame *out)
{
   if (!picture || !picture->pps || !picture->pps->sps || !nal || !out ||
       nal_size < 2 || nal_size > UINT16_MAX ||
       target_id == VA_INVALID_SURFACE)
      return -EINVAL;

   const struct pipe_h264_pps *pps = picture->pps;
   const struct pipe_h264_sps *sps = pps->sps;
   const struct pipe_h264_slice_header *header = picture->slice_parameter.header;
   const unsigned raw_type = picture->slice_parameter.slice_type[0];
   const unsigned slice_type = raw_type % 5;
   const uint8_t nal_header = *(const uint8_t *)nal;

   if (picture->slice_count != 1 || !picture->slice_parameter.slice_info_present ||
       picture->slice_parameter.slice_header_invalid || !header->present ||
       picture->slice_parameter.slice_data_offset[0] ||
       picture->slice_parameter.slice_data_size[0] != nal_size ||
       header->first_mb || raw_type > 9 || (nal_header & 0x80) ||
       (nal_header & 0x1f) != (slice_type == PIPE_H264_SLICE_TYPE_P ?
                              PIPE_H264_NAL_SLICE : PIPE_H264_NAL_IDR_SLICE) ||
       (slice_type != PIPE_H264_SLICE_TYPE_I && slice_type != PIPE_H264_SLICE_TYPE_P) ||
       picture->num_ref_frames > 1 || picture->frame_num > UINT16_MAX ||
       sps->pic_width_in_mbs_minus1 >= 128 || sps->pic_height_in_mbs_minus1 >= 128 ||
       picture->field_pic_flag || !sps->frame_mbs_only_flag ||
       sps->mb_adaptive_frame_field_flag || sps->chroma_format_idc != 1 ||
       sps->bit_depth_luma_minus8 || sps->bit_depth_chroma_minus8 ||
       sps->separate_colour_plane_flag || pps->num_slice_groups_minus1 ||
       pps->entropy_coding_mode_flag || pps->transform_8x8_mode_flag ||
       pps->weighted_pred_flag || pps->weighted_bipred_idc ||
       sps->pic_order_cnt_type > 2 || sps->log2_max_frame_num_minus4 > 12 ||
       sps->log2_max_pic_order_cnt_lsb_minus4 > 12)
      return -EOPNOTSUPP;

   VAPictureParameterBufferH264 params = {
      .CurrPic = {
         .picture_id = target_id,
         .frame_idx = picture->frame_num,
         .flags = picture->is_reference ? VA_PICTURE_H264_SHORT_TERM_REFERENCE : 0,
         .TopFieldOrderCnt = picture->field_order_cnt[0],
         .BottomFieldOrderCnt = picture->field_order_cnt[1],
      },
      .picture_width_in_mbs_minus1 = sps->pic_width_in_mbs_minus1,
      .picture_height_in_mbs_minus1 = sps->pic_height_in_mbs_minus1,
      .num_ref_frames = picture->num_ref_frames,
      .frame_num = picture->frame_num,
      .pic_init_qp_minus26 = pps->pic_init_qp_minus26,
      .pic_init_qs_minus26 = pps->pic_init_qs_minus26,
      .chroma_qp_index_offset = pps->chroma_qp_index_offset,
      .second_chroma_qp_index_offset = pps->second_chroma_qp_index_offset,
      .seq_fields.bits = {
         .chroma_format_idc = 1,
         .frame_mbs_only_flag = 1,
         .gaps_in_frame_num_value_allowed_flag = sps->gaps_in_frame_num_value_allowed_flag,
         .direct_8x8_inference_flag = sps->direct_8x8_inference_flag,
         .MinLumaBiPredSize8x8 = sps->MinLumaBiPredSize8x8,
         .log2_max_frame_num_minus4 = sps->log2_max_frame_num_minus4,
         .pic_order_cnt_type = sps->pic_order_cnt_type,
         .log2_max_pic_order_cnt_lsb_minus4 = sps->log2_max_pic_order_cnt_lsb_minus4,
         .delta_pic_order_always_zero_flag = sps->delta_pic_order_always_zero_flag,
      },
      .pic_fields.bits = {
         .constrained_intra_pred_flag = pps->constrained_intra_pred_flag,
         .pic_order_present_flag = pps->bottom_field_pic_order_in_frame_present_flag,
         .deblocking_filter_control_present_flag = pps->deblocking_filter_control_present_flag,
         .redundant_pic_cnt_present_flag = pps->redundant_pic_cnt_present_flag,
         .reference_pic_flag = picture->is_reference,
      },
   };
   VASliceParameterBufferH264 slice = {
      .slice_data_size = nal_size,
      .slice_data_flag = VA_SLICE_DATA_FLAG_ALL,
      .slice_data_bit_offset = header->data_bit_offset,
      .first_mb_in_slice = header->first_mb,
      .slice_type = raw_type,
      .disable_deblocking_filter_idc = header->disable_deblocking_filter_idc,
      .slice_qp_delta = header->qp_delta,
      .slice_alpha_c0_offset_div2 = header->alpha_c0_offset_div2,
      .slice_beta_offset_div2 = header->beta_offset_div2,
   };

   for (unsigned i = 0; i < ARRAY_SIZE(params.ReferenceFrames); i++)
      params.ReferenceFrames[i] = invalid_picture();
   for (unsigned i = 0; i < ARRAY_SIZE(slice.RefPicList0); i++) {
      slice.RefPicList0[i] = invalid_picture();
      slice.RefPicList1[i] = invalid_picture();
   }

   if (slice_type == PIPE_H264_SLICE_TYPE_P) {
      if (picture->num_ref_frames != 1 || !reference ||
          reference != picture->ref[0] || reference_id == VA_INVALID_SURFACE ||
          reference_id == target_id || header->num_ref_idx_l0_active_minus1 ||
          !picture->top_is_reference[0] || !picture->bottom_is_reference[0] ||
          picture->is_long_term[0])
         return -EOPNOTSUPP;
      params.ReferenceFrames[0] = (VAPictureH264) {
         .picture_id = reference_id,
         .frame_idx = picture->frame_num_list[0],
         .flags = VA_PICTURE_H264_SHORT_TERM_REFERENCE,
         .TopFieldOrderCnt = (int32_t)picture->field_order_cnt_list[0][0],
         .BottomFieldOrderCnt = (int32_t)picture->field_order_cnt_list[0][1],
      };
      slice.RefPicList0[0] = params.ReferenceFrames[0];
   } else if (reference || picture->ref[0]) {
      return -EOPNOTSUPP;
   }

   const VAIQMatrixBufferH264 *iq_ptr = NULL;
   VAIQMatrixBufferH264 iq = {0};

   /* No scaling list means the Baseline defaults */
   if (pps->ScalingList4x4[0][0] || pps->ScalingList8x8[0][0]) {
      memcpy(iq.ScalingList4x4, pps->ScalingList4x4, sizeof(iq.ScalingList4x4));
      memcpy(iq.ScalingList8x8, pps->ScalingList8x8, sizeof(iq.ScalingList8x8));
      iq_ptr = &iq;
   }
   return remesa_va_h264_frame_build(target_id, &params, sizeof(params), iq_ptr,
                                   iq_ptr ? sizeof(iq) : 0, &slice, 1,
                                   nal, nal_size, out);
}
