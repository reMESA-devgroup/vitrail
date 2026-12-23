/* SPDX-License-Identifier: MIT */
#ifndef REMESA_VAAPI_H264_H
#define REMESA_VAAPI_H264_H

#include <stddef.h>
#include <stdint.h>
#include <va/va.h>

/* VA_PICTURE_H264_NON_EXISTING was added to libva 2.24. Keep the documented
 * ABI bit available when building against earlier headers. */
#ifndef VA_PICTURE_H264_NON_EXISTING
#define VA_PICTURE_H264_NON_EXISTING 0x00000020u
#endif

#define REMESA_VA_H264_MAX_SLICES 256u
#define REMESA_VA_H264_MAX_REFS 16u
#define REMESA_VA_H264_MAX_CONTEXT_SURFACES 64u
#define REMESA_VA_H264_MAX_DIMENSION 4096u

struct remesa_va_h264_picture_info {
	uint32_t width;
	uint32_t height;
	uint32_t macroblocks;
	uint32_t current_surface;
	uint32_t current_frame_idx;
	uint32_t current_flags;
	uint16_t frame_num;
	uint8_t num_ref_frames;
	uint8_t entropy_coding;
	uint8_t weighted_pred;
	uint8_t weighted_bipred;
	uint8_t transform_8x8;
	uint8_t gaps_in_frame_num_allowed;
	uint8_t direct_8x8_inference;
	uint8_t delta_pic_order_always_zero;
	uint8_t constrained_intra_pred;
	uint8_t pic_order_present;
	uint8_t deblocking_filter_control_present;
	uint8_t redundant_pic_cnt_present;
	uint8_t reference_pic;
	uint8_t min_luma_bipred_size_8x8;
	uint8_t pic_order_cnt_type;
	uint8_t log2_max_frame_num;
	uint8_t log2_max_pic_order_cnt_lsb;
	int8_t pic_init_qp_minus26;
	int8_t pic_init_qs_minus26;
	int8_t chroma_qp_index_offset;
	int8_t second_chroma_qp_index_offset;
	int32_t current_top_poc;
	int32_t current_bottom_poc;
	struct {
		uint32_t surface;
		uint32_t frame_idx;
		uint32_t flags;
		int32_t top_poc;
		int32_t bottom_poc;
	} references[REMESA_VA_H264_MAX_REFS];
};

struct remesa_va_h264_slice_span {
	uint32_t data_offset;
	uint32_t data_bytes;
	uint32_t first_mb;
	uint16_t header_bit_offset;
	uint8_t slice_type;
	uint8_t active_l0;
	uint8_t active_l1;
	uint8_t cabac_init_idc;
	uint8_t deblocking_idc;
	uint8_t direct_spatial_mv_pred;
	uint8_t luma_weight_l0_flag;
	uint8_t chroma_weight_l0_flag;
	uint8_t luma_weight_l1_flag;
	uint8_t chroma_weight_l1_flag;
	uint8_t luma_log2_weight_denom;
	uint8_t chroma_log2_weight_denom;
	int8_t slice_qp_delta;
	int8_t slice_alpha_c0_offset_div2;
	int8_t slice_beta_offset_div2;
	uint8_t ref_l0_dpb_index[32];
	uint8_t ref_l1_dpb_index[32];
	int16_t luma_weight_l0[32];
	int16_t luma_offset_l0[32];
	int16_t chroma_weight_l0[32][2];
	int16_t chroma_offset_l0[32][2];
	int16_t luma_weight_l1[32];
	int16_t luma_offset_l1[32];
	int16_t chroma_weight_l1[32][2];
	int16_t chroma_offset_l1[32][2];
};

/* Validate the subset represented by libva's standard H.264 buffers before
 * any BO is mapped or any kernel operation is issued. Unsupported interlace,
 * FMO, chroma and bit-depth modes fail closed. */
int remesa_va_h264_validate_picture(const VAPictureParameterBufferH264 *in,
				    struct remesa_va_h264_picture_info *out);
int remesa_va_h264_validate_context_geometry(
	const struct remesa_va_h264_picture_info *picture,
	uint32_t context_width, uint32_t context_height);
int remesa_va_h264_validate_iq_matrix(const VAIQMatrixBufferH264 *in);
/* Require the current target and every real DPB reference to belong to this
 * context's live target set. Non-existing pictures are not admitted. */
int remesa_va_h264_validate_dpb_surfaces(
	const struct remesa_va_h264_picture_info *picture,
	const VASurfaceID *context_targets, size_t target_count);
/* Return the unique output/reference surfaces that a decode job must retain.
 * The current target is element zero; reference surfaces follow in DPB order.
 */
int remesa_va_h264_collect_surface_set(
	const struct remesa_va_h264_picture_info *picture,
	const VASurfaceID *context_targets, size_t target_count,
	VASurfaceID *surfaces, size_t surface_capacity, size_t *surface_count);
int remesa_va_h264_validate_slices(
	const VAPictureParameterBufferH264 *picture,
	const VASliceParameterBufferH264 *slices, size_t slice_count,
	uint64_t bitstream_bytes,
	struct remesa_va_h264_slice_span *out, size_t out_capacity);

#endif
