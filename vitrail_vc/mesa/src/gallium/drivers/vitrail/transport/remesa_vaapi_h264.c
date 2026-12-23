/* SPDX-License-Identifier: MIT */
#include "remesa_vaapi_h264.h"

#include <errno.h>
#include <string.h>

static int
bytes_are_zero(const void *data, size_t bytes)
{
	const uint8_t *p = data;
	size_t i;

	for (i = 0; i < bytes; i++)
		if (p[i])
			return 0;
	return 1;
}

static int
picture_ref_valid(const VAPictureH264 *picture)
{
	const uint32_t known = VA_PICTURE_H264_INVALID |
		VA_PICTURE_H264_TOP_FIELD | VA_PICTURE_H264_BOTTOM_FIELD |
		VA_PICTURE_H264_SHORT_TERM_REFERENCE |
		VA_PICTURE_H264_LONG_TERM_REFERENCE |
		VA_PICTURE_H264_NON_EXISTING;

	if (!bytes_are_zero(picture->va_reserved,
			    sizeof(picture->va_reserved)) ||
	    (picture->flags & ~known) ||
	    ((picture->flags & VA_PICTURE_H264_SHORT_TERM_REFERENCE) &&
	     (picture->flags & VA_PICTURE_H264_LONG_TERM_REFERENCE)))
		return 0;
	if (!(picture->flags & VA_PICTURE_H264_INVALID) &&
	    (picture->flags & (VA_PICTURE_H264_TOP_FIELD |
			       VA_PICTURE_H264_BOTTOM_FIELD)))
		return 0;
	return 1;
}

static const uint8_t h264_default_scaling4[2][16] = {
	{ 6, 13, 20, 28, 13, 20, 28, 32,
	  20, 28, 32, 37, 28, 32, 37, 42 },
	{ 10, 14, 20, 24, 14, 20, 24, 27,
	  20, 24, 27, 30, 24, 27, 30, 34 },
};

static const uint8_t h264_default_scaling8[2][64] = {
	{
		6, 10, 13, 16, 18, 23, 25, 27,
		10, 11, 16, 18, 23, 25, 27, 29,
		13, 16, 18, 23, 25, 27, 29, 31,
		16, 18, 23, 25, 27, 29, 31, 33,
		18, 23, 25, 27, 29, 31, 33, 36,
		23, 25, 27, 29, 31, 33, 36, 38,
		25, 27, 29, 31, 33, 36, 38, 40,
		27, 29, 31, 33, 36, 38, 40, 42,
	},
	{
		9, 13, 15, 17, 19, 21, 22, 24,
		13, 13, 17, 19, 21, 22, 24, 25,
		15, 17, 19, 21, 22, 24, 25, 27,
		17, 19, 21, 22, 24, 25, 27, 28,
		19, 21, 22, 24, 25, 27, 28, 30,
		21, 22, 24, 25, 27, 28, 30, 32,
		22, 24, 25, 27, 28, 30, 32, 33,
		24, 25, 27, 28, 30, 32, 33, 35,
	},
};

int
remesa_va_h264_validate_picture(const VAPictureParameterBufferH264 *in,
				struct remesa_va_h264_picture_info *out)
{
	uint32_t width, height;

	if (!in || !out)
		return -EINVAL;
	if (!bytes_are_zero(in->va_reserved, sizeof(in->va_reserved)))
		return -EINVAL;
	if (!picture_ref_valid(&in->CurrPic))
		return -EINVAL;
	if (in->CurrPic.flags & VA_PICTURE_H264_INVALID)
		return -EINVAL;
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
	if (!in->seq_fields.bits.frame_mbs_only_flag ||
	    in->seq_fields.bits.mb_adaptive_frame_field_flag ||
	    in->pic_fields.bits.field_pic_flag ||
	    in->seq_fields.bits.chroma_format_idc != 1 ||
	    in->seq_fields.bits.residual_colour_transform_flag ||
	    in->bit_depth_luma_minus8 || in->bit_depth_chroma_minus8 ||
	    in->num_slice_groups_minus1 || in->num_ref_frames > REMESA_VA_H264_MAX_REFS ||
	    in->seq_fields.bits.log2_max_frame_num_minus4 > 12 ||
	    in->seq_fields.bits.pic_order_cnt_type > 2 ||
	    (in->seq_fields.bits.pic_order_cnt_type == 0 &&
	     in->seq_fields.bits.log2_max_pic_order_cnt_lsb_minus4 > 12) ||
	    in->pic_fields.bits.entropy_coding_mode_flag ||
	    in->pic_fields.bits.transform_8x8_mode_flag ||
	    in->pic_fields.bits.weighted_bipred_idc != 0 ||
	    in->pic_init_qp_minus26 < -26 || in->pic_init_qp_minus26 > 25 ||
	    in->pic_init_qs_minus26 < -26 || in->pic_init_qs_minus26 > 25 ||
	    in->chroma_qp_index_offset < -12 || in->chroma_qp_index_offset > 12 ||
	    in->second_chroma_qp_index_offset < -12 ||
	    in->second_chroma_qp_index_offset > 12)
		return -EOPNOTSUPP;
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

	width = ((uint32_t)in->picture_width_in_mbs_minus1 + 1u) * 16u;
	height = ((uint32_t)in->picture_height_in_mbs_minus1 + 1u) * 16u;
	if (!width || !height || width > REMESA_VA_H264_MAX_DIMENSION ||
	    height > REMESA_VA_H264_MAX_DIMENSION)
		return -ERANGE;

	for (unsigned i = 0; i < REMESA_VA_H264_MAX_REFS; i++) {
		if (!picture_ref_valid(&in->ReferenceFrames[i]))
			return -EINVAL;
		if (i >= in->num_ref_frames &&
		    !(in->ReferenceFrames[i].flags & VA_PICTURE_H264_INVALID))
			return -EINVAL;
	}

	*out = (struct remesa_va_h264_picture_info) {
		.width = width,
		.height = height,
		.macroblocks = width / 16u * (height / 16u),
		.current_surface = in->CurrPic.picture_id,
		.current_frame_idx = in->CurrPic.frame_idx,
		.current_flags = in->CurrPic.flags,
		.frame_num = in->frame_num,
		.num_ref_frames = in->num_ref_frames,
		.entropy_coding = in->pic_fields.bits.entropy_coding_mode_flag,
		.weighted_pred = in->pic_fields.bits.weighted_pred_flag,
		.weighted_bipred = in->pic_fields.bits.weighted_bipred_idc,
		.transform_8x8 = in->pic_fields.bits.transform_8x8_mode_flag,
		.gaps_in_frame_num_allowed =
			in->seq_fields.bits.gaps_in_frame_num_value_allowed_flag,
		.direct_8x8_inference = in->seq_fields.bits.direct_8x8_inference_flag,
		.delta_pic_order_always_zero =
			in->seq_fields.bits.delta_pic_order_always_zero_flag,
		.constrained_intra_pred = in->pic_fields.bits.constrained_intra_pred_flag,
		.pic_order_present = in->pic_fields.bits.pic_order_present_flag,
		.deblocking_filter_control_present =
			in->pic_fields.bits.deblocking_filter_control_present_flag,
		.redundant_pic_cnt_present =
			in->pic_fields.bits.redundant_pic_cnt_present_flag,
		.reference_pic = in->pic_fields.bits.reference_pic_flag,
		.min_luma_bipred_size_8x8 = in->seq_fields.bits.MinLumaBiPredSize8x8,
		.pic_order_cnt_type = in->seq_fields.bits.pic_order_cnt_type,
		.log2_max_frame_num = in->seq_fields.bits.log2_max_frame_num_minus4 + 4u,
		.log2_max_pic_order_cnt_lsb =
			in->seq_fields.bits.pic_order_cnt_type == 0 ?
			in->seq_fields.bits.log2_max_pic_order_cnt_lsb_minus4 + 4u : 0,
		.pic_init_qp_minus26 = in->pic_init_qp_minus26,
		.pic_init_qs_minus26 = in->pic_init_qs_minus26,
		.chroma_qp_index_offset = in->chroma_qp_index_offset,
		.second_chroma_qp_index_offset = in->second_chroma_qp_index_offset,
		.current_top_poc = in->CurrPic.TopFieldOrderCnt,
		.current_bottom_poc = in->CurrPic.BottomFieldOrderCnt,
	};
	for (unsigned i = 0; i < REMESA_VA_H264_MAX_REFS; i++) {
		const VAPictureH264 *ref = &in->ReferenceFrames[i];
		out->references[i].surface = ref->picture_id;
		out->references[i].frame_idx = ref->frame_idx;
		out->references[i].flags = ref->flags;
		out->references[i].top_poc = ref->TopFieldOrderCnt;
		out->references[i].bottom_poc = ref->BottomFieldOrderCnt;
	}
	return 0;
}

int
remesa_va_h264_validate_context_geometry(
	const struct remesa_va_h264_picture_info *picture,
	uint32_t context_width, uint32_t context_height)
{
	uint32_t coded_context_width, coded_context_height;

	if (!picture || !picture->width || !picture->height ||
	    !context_width || !context_height)
		return -EINVAL;
	if (context_width > REMESA_VA_H264_MAX_DIMENSION ||
	    context_height > REMESA_VA_H264_MAX_DIMENSION)
		return -ERANGE;
	/* VA context dimensions are visible pixels; H.264 picture parameters
	 * describe the macroblock-rounded coded extent. */
	coded_context_width = (context_width + 15u) & ~15u;
	coded_context_height = (context_height + 15u) & ~15u;
	if (picture->width > coded_context_width ||
	    picture->height > coded_context_height)
		return -ERANGE;
	return 0;
}

int
remesa_va_h264_validate_iq_matrix(const VAIQMatrixBufferH264 *in)
{
	unsigned list, entry;
	int flat16 = 1;

	if (!in)
		return -EINVAL;
	for (list = 0; list < 6; list++) {
		for (entry = 0; entry < 16; entry++) {
			if (!in->ScalingList4x4[list][entry])
				return -EINVAL;
			flat16 &= in->ScalingList4x4[list][entry] == 16;
		}
	}
	for (list = 0; list < 2; list++) {
		for (entry = 0; entry < 64; entry++) {
			if (!in->ScalingList8x8[list][entry])
				return -EINVAL;
			flat16 &= in->ScalingList8x8[list][entry] == 16;
		}
	}
	/* VA represents the no-scaling-matrix H.264 case with flat 16 values.
	 * The firmware default also covers the standard default lists below; custom
	 * matrices still need an explicit MSVDX IQ-state command and are rejected.
	 * Ignore va_reserved: FFmpeg fills this structure's matrix arrays directly
	 * without initializing the ABI padding, and the backend never consumes it. */
	if (flat16)
		return 0;
	for (list = 0; list < 6; list++) {
		const uint8_t *expected = h264_default_scaling4[list < 3 ? 0 : 1];
		if (memcmp(in->ScalingList4x4[list], expected, 16))
			return -EOPNOTSUPP;
	}
	for (list = 0; list < 2; list++)
		if (memcmp(in->ScalingList8x8[list], h264_default_scaling8[list], 64))
			return -EOPNOTSUPP;
	return 0;
}

static int
surface_in_context(VASurfaceID surface, const VASurfaceID *targets,
		   size_t target_count)
{
	for (size_t i = 0; i < target_count; i++)
		if (targets[i] == surface)
			return 1;
	return 0;
}

int
remesa_va_h264_validate_dpb_surfaces(
	const struct remesa_va_h264_picture_info *picture,
	const VASurfaceID *context_targets, size_t target_count)
{
	if (!picture || !context_targets || !target_count ||
	    target_count > REMESA_VA_H264_MAX_CONTEXT_SURFACES ||
	    picture->num_ref_frames > REMESA_VA_H264_MAX_REFS ||
	    picture->current_surface == VA_INVALID_SURFACE ||
	    !surface_in_context(picture->current_surface, context_targets,
			    target_count))
		return -EINVAL;

	for (size_t i = 0; i < target_count; i++) {
		if (context_targets[i] == VA_INVALID_SURFACE)
			return -EINVAL;
		for (size_t j = 0; j < i; j++)
			if (context_targets[i] == context_targets[j])
				return -EINVAL;
	}
	for (unsigned i = picture->num_ref_frames;
	     i < REMESA_VA_H264_MAX_REFS; i++)
		if (!(picture->references[i].flags & VA_PICTURE_H264_INVALID))
			return -EINVAL;

	for (unsigned i = 0; i < picture->num_ref_frames; i++) {
		uint32_t ref_flags = picture->references[i].flags;
		VASurfaceID ref_surface = picture->references[i].surface;

		if (ref_flags & VA_PICTURE_H264_INVALID)
			continue;
		if (ref_flags & VA_PICTURE_H264_NON_EXISTING)
			return -EOPNOTSUPP;
		if (ref_surface == VA_INVALID_SURFACE ||
		    ref_surface == picture->current_surface ||
		    !surface_in_context(ref_surface, context_targets, target_count))
			return -EINVAL;
	}
	return 0;
}

int
remesa_va_h264_collect_surface_set(
	const struct remesa_va_h264_picture_info *picture,
	const VASurfaceID *context_targets, size_t target_count,
	VASurfaceID *surfaces, size_t surface_capacity, size_t *surface_count)
{
	VASurfaceID selected[REMESA_VA_H264_MAX_REFS + 1u];
	size_t count = 0;
	int error;

	if (!surfaces || !surface_count || !surface_capacity)
		return -EINVAL;
	*surface_count = 0;
	error = remesa_va_h264_validate_dpb_surfaces(
		picture, context_targets, target_count);
	if (error)
		return error;
	if (surface_capacity > REMESA_VA_H264_MAX_REFS + 1u)
		surface_capacity = REMESA_VA_H264_MAX_REFS + 1u;

	/* The decode destination must be retained even for an IDR frame. */
	selected[count++] = picture->current_surface;
	for (unsigned i = 0; i < picture->num_ref_frames; i++) {
		uint32_t flags = picture->references[i].flags;
		VASurfaceID candidate = picture->references[i].surface;
		int seen = 0;

		if (flags & VA_PICTURE_H264_INVALID)
			continue;
		for (size_t j = 0; j < count; j++)
			if (selected[j] == candidate) {
				seen = 1;
				break;
			}
		if (seen)
			continue;
		selected[count++] = candidate;
	}
	if (count > surface_capacity)
		return -ENOSPC;
	memcpy(surfaces, selected, count * sizeof(selected[0]));
	*surface_count = count;
	return 0;
}

int
remesa_va_h264_validate_slices(
	const VAPictureParameterBufferH264 *picture,
	const VASliceParameterBufferH264 *slices, size_t slice_count,
	uint64_t bitstream_bytes,
	struct remesa_va_h264_slice_span *out, size_t out_capacity)
{
	struct remesa_va_h264_picture_info info;
	uint32_t previous_mb = 0;
	uint64_t previous_end = 0;
	int error;

	if (!picture || !slices || !out || !slice_count ||
	    slice_count > REMESA_VA_H264_MAX_SLICES || out_capacity < slice_count ||
	    !bitstream_bytes || bitstream_bytes > UINT32_MAX)
		return -EINVAL;
	error = remesa_va_h264_validate_picture(picture, &info);
	if (error)
		return error;

	for (size_t i = 0; i < slice_count; i++) {
		const VASliceParameterBufferH264 *s = &slices[i];
		uint8_t ref_l0[32], ref_l1[32];
		uint64_t start = s->slice_data_offset;
		uint64_t end = start + s->slice_data_size;
		uint64_t header_bits = (uint64_t)s->slice_data_size * 8u;
		unsigned normalized_type = s->slice_type % 5u;
		unsigned active_l0 = normalized_type == 2u || normalized_type == 4u ? 0u :
			s->num_ref_idx_l0_active_minus1 + 1u;
		unsigned active_l1 = normalized_type == 1u ?
			s->num_ref_idx_l1_active_minus1 + 1u : 0u;
		memset(ref_l0, 0xff, sizeof(ref_l0));
		memset(ref_l1, 0xff, sizeof(ref_l1));

		if (!bytes_are_zero(s->va_reserved, sizeof(s->va_reserved)) ||
		    !s->slice_data_size || s->slice_data_flag != VA_SLICE_DATA_FLAG_ALL ||
		    end < start || end > bitstream_bytes || start < previous_end ||
		    s->slice_data_bit_offset >= header_bits ||
		    s->first_mb_in_slice >= info.macroblocks ||
		    (i && s->first_mb_in_slice <= previous_mb) ||
		    s->slice_type > 9 ||
		    (active_l0 && s->num_ref_idx_l0_active_minus1 >= 32) ||
		    (active_l1 && s->num_ref_idx_l1_active_minus1 >= 32) ||
		    s->cabac_init_idc > 2 ||
		    s->disable_deblocking_filter_idc > 2 ||
		    s->luma_log2_weight_denom > 7 || s->chroma_log2_weight_denom > 7 ||
		    s->direct_spatial_mv_pred_flag > 1 || s->luma_weight_l0_flag > 1 ||
		    s->chroma_weight_l0_flag > 1 || s->luma_weight_l1_flag > 1 ||
		    s->chroma_weight_l1_flag > 1 || s->slice_qp_delta < -51 ||
		    s->slice_qp_delta > 51 || s->slice_alpha_c0_offset_div2 < -6 ||
		    s->slice_alpha_c0_offset_div2 > 6 ||
		    s->slice_beta_offset_div2 < -6 || s->slice_beta_offset_div2 > 6)
			return -EINVAL;

		/* Slice reference lists may only name entries from this picture's DPB.
		 * VA marks unused list entries INVALID; those entries are ignored. */
		for (unsigned list = 0; list < 2; list++) {
			const VAPictureH264 *refs = list ? s->RefPicList1 : s->RefPicList0;
			unsigned active = list ? active_l1 : active_l0;
			for (unsigned r = 0; r < active; r++) {
				unsigned found = REMESA_VA_H264_MAX_REFS;
				if (!picture_ref_valid(&refs[r]))
					return -EINVAL;
				if (refs[r].flags & VA_PICTURE_H264_INVALID)
					return -EINVAL;
				for (unsigned d = 0; d < picture->num_ref_frames; d++)
					if (!(picture->ReferenceFrames[d].flags & VA_PICTURE_H264_INVALID) &&
					    refs[r].picture_id == picture->ReferenceFrames[d].picture_id &&
					    refs[r].frame_idx == picture->ReferenceFrames[d].frame_idx &&
					    refs[r].flags == picture->ReferenceFrames[d].flags) {
						found = d;
						break;
					}
				if (found == REMESA_VA_H264_MAX_REFS)
					return -EINVAL;
				if (list)
					ref_l1[r] = found;
				else
					ref_l0[r] = found;
			}
		}

		out[i] = (struct remesa_va_h264_slice_span) {
			.data_offset = s->slice_data_offset,
			.data_bytes = s->slice_data_size,
			.first_mb = s->first_mb_in_slice,
			.header_bit_offset = s->slice_data_bit_offset,
			.slice_type = s->slice_type,
			.active_l0 = active_l0,
			.active_l1 = active_l1,
			.cabac_init_idc = s->cabac_init_idc,
			.deblocking_idc = s->disable_deblocking_filter_idc,
			.direct_spatial_mv_pred = s->direct_spatial_mv_pred_flag,
			.luma_weight_l0_flag = s->luma_weight_l0_flag,
			.chroma_weight_l0_flag = s->chroma_weight_l0_flag,
			.luma_weight_l1_flag = s->luma_weight_l1_flag,
			.chroma_weight_l1_flag = s->chroma_weight_l1_flag,
			.luma_log2_weight_denom = s->luma_log2_weight_denom,
			.chroma_log2_weight_denom = s->chroma_log2_weight_denom,
			.slice_qp_delta = s->slice_qp_delta,
			.slice_alpha_c0_offset_div2 = s->slice_alpha_c0_offset_div2,
			.slice_beta_offset_div2 = s->slice_beta_offset_div2,
		};
		memcpy(out[i].ref_l0_dpb_index, ref_l0, sizeof(ref_l0));
		memcpy(out[i].ref_l1_dpb_index, ref_l1, sizeof(ref_l1));
		memcpy(out[i].luma_weight_l0, s->luma_weight_l0,
		       sizeof(out[i].luma_weight_l0));
		memcpy(out[i].luma_offset_l0, s->luma_offset_l0,
		       sizeof(out[i].luma_offset_l0));
		memcpy(out[i].chroma_weight_l0, s->chroma_weight_l0,
		       sizeof(out[i].chroma_weight_l0));
		memcpy(out[i].chroma_offset_l0, s->chroma_offset_l0,
		       sizeof(out[i].chroma_offset_l0));
		memcpy(out[i].luma_weight_l1, s->luma_weight_l1,
		       sizeof(out[i].luma_weight_l1));
		memcpy(out[i].luma_offset_l1, s->luma_offset_l1,
		       sizeof(out[i].luma_offset_l1));
		memcpy(out[i].chroma_weight_l1, s->chroma_weight_l1,
		       sizeof(out[i].chroma_weight_l1));
		memcpy(out[i].chroma_offset_l1, s->chroma_offset_l1,
		       sizeof(out[i].chroma_offset_l1));
		previous_mb = s->first_mb_in_slice;
		previous_end = end;
	}
	return 0;
}
