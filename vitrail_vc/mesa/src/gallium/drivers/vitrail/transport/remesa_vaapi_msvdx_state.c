/* SPDX-License-Identifier: MIT */
/* Reference implementation notice (public psb_video): */
/*
 * Copyright (c) 2011 Intel Corporation. All Rights Reserved.
 * Copyright (c) Imagination Technologies Limited, UK
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sub license, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice (including the
 * next paragraph) shall be included in all copies or substantial portions
 * of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT.
 * IN NO EVENT SHALL PRECISION INSIGHT AND/OR ITS SUPPLIERS BE LIABLE FOR
 * ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * Authors:
 *    Waldo Bastian <waldo.bastian@intel.com>
 *
 */
/* Development also consulted the historical psb_drv_video.so binary.
 * See COMMAND-PROVENANCE.md in the review directory: public matches are
 * identified separately from unresolved Poulsbo-specific details.
 */
#include "remesa_vaapi_msvdx_state.h"

#include <errno.h>
#include <stdbool.h>
#include <string.h>

/* Register offsets and fields follow the MIT-licensed PSB/MRST implementation
 * in Intel/Imagination psb_video, src/mrst/psb_H264.c and the corresponding
 * MSVDX_VEC register headers. MRST-to-Poulsbo equivalence remains unverified.
 */
enum {
	CMD_REGVALPAIR_WRITE = 0x10000000u,
	CMD_DMA = 0xc0000000u,
	CMD_CONDITIONAL_SKIP = 0x80000000u,
	CMD_DMA_SIZE_MASK = 0x0000ffffu,
	SKIP_ON_CONTEXT_SWITCH = 1u,
	REG_ENTDEC_FE_CONTROL = 0x0000080cu,
	REG_H264_FE_SPS0 = 0x00000a00u,
	REG_H264_FE_PPS0 = 0x00000a04u,
	REG_H264_FE_CUR_PIC0 = 0x00000a08u,
	REG_H264_FE_SLICE0 = 0x00000a0cu,
	REG_H264_FE_SLICE1 = 0x00000a10u,
	REG_H264_FE_SLICE2 = 0x00000a18u,
	REG_ENTDEC_BE_CONTROL = 0x00000810u,
	REG_H264_BE_SPS0 = 0x00000ad8u,
	REG_H264_WEIGHTED_FACTORS_A = 0x00001200u,
	REG_VEC_VLC_TABLE_ADDR0 = 0x000008ecu,
	POULSBO_REGISTER_TAG = 0x04800000u,
};

static const uint32_t h264_vlc_table_addresses[] = {
	0x00026000u, 0x000738a0u, 0x000828f4u, 0x000a312du,
	0x000b5959u, 0x000c517bu, 0x000d1196u, 0x000db1adu,
	0x000e21beu, 0x000e59c8u, 0x000e79cdu, 0x000eb1d3u,
	0x000ed1d8u, 0x000f09ddu, 0x000f71e7u, 0x000001f6u,
	0x1256a4ddu, 0x01489292u, 0x11248050u, 0x00000002u,
	0x00002a02u, 0x0108282au,
};

/* Poulsbo RENDEC sequential register-write record. */
static uint32_t
rendec_write(unsigned reg, unsigned words)
{
	return ((2u * words - 1u) << 16) | ((reg / 4u) << 4) | 3u;
}

static void
put_le32(uint8_t *output, size_t offset, uint32_t value)
{
	output[offset] = (uint8_t)value;
	output[offset + 1] = (uint8_t)(value >> 8);
	output[offset + 2] = (uint8_t)(value >> 16);
	output[offset + 3] = (uint8_t)(value >> 24);
}

int
remesa_vaapi_msvdx_h264_vlc_registers_encode(uint8_t *output,
					     size_t output_bytes)
{
	uint8_t temporary[REMESA_MSVDX_H264_VLC_REGISTER_COMMAND_SIZE];
	const size_t count = sizeof(h264_vlc_table_addresses) /
		sizeof(h264_vlc_table_addresses[0]);

	if (!output || output_bytes < sizeof(temporary) ||
	    count != 22 || sizeof(temporary) != 4 + count * 8)
		return -EINVAL;
	memset(temporary, 0, sizeof(temporary));
	/* Poulsbo VLC setup uses an explicit pair count and tagged register
	 * addresses. The consecutive-value form is not this command. */
	put_le32(temporary, 0, CMD_REGVALPAIR_WRITE | (uint32_t)count);
	for (size_t i = 0; i < count; i++) {
		put_le32(temporary, 4 + i * 8, POULSBO_REGISTER_TAG |
			 (REG_VEC_VLC_TABLE_ADDR0 + (uint32_t)i * 4u));
		put_le32(temporary, 8 + i * 8, h264_vlc_table_addresses[i]);
	}
	memcpy(output, temporary, sizeof(temporary));
	return 0;
}

int
remesa_vaapi_msvdx_h264_vlc_setup_encode(
	uint8_t *output, size_t output_bytes, uint32_t source_bo_offset,
	struct remesa_vaapi_msvdx_relocation *source_relocation)
{
	uint8_t temporary[REMESA_MSVDX_H264_VLC_SETUP_COMMAND_SIZE] = {0};
	uint8_t registers[REMESA_MSVDX_H264_VLC_REGISTER_COMMAND_SIZE];
	const uint32_t subcommands =
		(4u + REMESA_MSVDX_H264_VLC_REGISTER_COMMAND_SIZE) / 4u;
	struct remesa_vaapi_msvdx_relocation relocation = {
		.command_segment = REMESA_MSVDX_SEGMENT_PRELOAD_LLDMA,
		.command_offset = REMESA_MSVDX_H264_VLC_RELOCATION_OFFSET,
		.source_bo_offset = source_bo_offset,
		.source_bytes = REMESA_MSVDX_H264_VLC_TABLE_BYTES,
		.resource_role = REMESA_MSVDX_RESOURCE_H264_VLC_TABLE,
		.source_surface = VA_INVALID_SURFACE,
	};
	int error;

	if (!output || !source_relocation ||
	    output_bytes < sizeof(temporary) || (source_bo_offset & 1u) ||
	    source_bo_offset >= 0xffffu ||
	    source_bo_offset > UINT32_MAX - REMESA_MSVDX_H264_VLC_TABLE_BYTES ||
	    REMESA_MSVDX_H264_VLC_TABLE_BYTES > CMD_DMA_SIZE_MASK)
		return -EINVAL;
	error = remesa_vaapi_msvdx_h264_vlc_registers_encode(
		registers, sizeof(registers));
	if (error)
		return error;
	put_le32(temporary, 0,
		 CMD_CONDITIONAL_SKIP | (SKIP_ON_CONTEXT_SWITCH << 20) |
		 subcommands);
	put_le32(temporary, 4, CMD_DMA);
	memcpy(temporary + 8, registers, sizeof(registers));
	memcpy(output, temporary, sizeof(temporary));
	*source_relocation = relocation;
	return 0;
}

static uint32_t
legacy_stride_mode(uint32_t width, uint32_t pitch)
{
	uint32_t expected;

	if (width <= 512u)
		expected = 512u;
	else if (width <= 1024u)
		expected = 1024u;
	else if (width <= 1280u)
		expected = 1280u;
	else if (width <= 2048u)
		expected = 2048u;
	else if (width <= 4096u)
		expected = 4096u;
	else
		return UINT32_MAX;
	if (pitch != expected)
		return UINT32_MAX;
	switch (expected) {
	case 512: return 4;
	case 1024: return 5;
	case 1280: return 2;
	case 2048: return 6;
	case 4096: return 7;
	default: return UINT32_MAX;
	}
}

int
remesa_vaapi_msvdx_h264_baseline_frontend_encode(
	const struct remesa_va_h264_frame *frame, VAProfile profile,
	size_t slice_index,
	uint8_t *output, size_t output_bytes)
{
	const struct remesa_va_h264_picture_info *p;
	const struct remesa_va_h264_slice_span *s;
	uint32_t width_mbs, height_mbs, slice_type, slice_qpy;
	uint32_t sps0, pps0, cur_pic0, slice0, slice1, slice2;

	if (profile != REMESA_VA_PROFILE_H264_BASELINE)
		return -EOPNOTSUPP;
	if (!frame || !frame->slices || slice_index >= frame->slice_count ||
	    !output || output_bytes < REMESA_MSVDX_H264_FRONTEND_STATE_MAX_SIZE)
		return -EINVAL;
	p = &frame->picture;
	s = &frame->slices[slice_index];
	if ((p->width & 15u) || (p->height & 15u))
		return -EOPNOTSUPP;
	width_mbs = p->width / 16u;
	height_mbs = p->height / 16u;
	if (!width_mbs || !height_mbs || width_mbs > 128u || height_mbs > 128u ||
	    p->macroblocks != width_mbs * height_mbs || p->macroblocks > 8192u ||
	    s->first_mb >= p->macroblocks || slice_index > 0x3fffu ||
	    s->slice_type > 9 || s->cabac_init_idc > 2 ||
	    s->active_l0 > 32 || s->active_l1 > 32)
		return -EOPNOTSUPP;
	slice_qpy = (uint32_t)(26 + p->pic_init_qp_minus26 + s->slice_qp_delta);
	if (slice_qpy > 51)
		return -EINVAL;
	/* VA slice types P,B,I,SP,SI map to the MSVDX 2-bit encoding. */
	switch (s->slice_type % 5u) {
	case 0: slice_type = 1; break;
	case 1: slice_type = 2; break;
	case 2: slice_type = 0; break;
	case 3: slice_type = 1; break;
	default: slice_type = 0; break;
	}

	sps0 = ((uint32_t)p->min_luma_bipred_size_8x8 << 11) |
		((uint32_t)p->direct_8x8_inference << 10) |
		(1u << 9) | /* 4:2:0 */
		(1u << 8) | /* progressive frame_mbs_only */
		(width_mbs - 1u);
	pps0 = ((uint32_t)p->transform_8x8 << 0) |
		((uint32_t)p->constrained_intra_pred << 1) |
		((uint32_t)p->entropy_coding << 2);
	cur_pic0 = ((p->macroblocks - 1u) << 16) |
		((height_mbs - 1u) << 8);
	slice0 = (slice_type << 16) |
		((uint32_t)s->cabac_init_idc << 14) |
		(uint32_t)slice_index;
	slice1 = ((s->first_mb / width_mbs) << 24) |
		((s->first_mb % width_mbs) << 16) |
		(slice_qpy << 10) |
		(s->active_l1 ? (uint32_t)(s->active_l1 - 1u) << 5 : 0) |
		(s->active_l0 ? (uint32_t)(s->active_l0 - 1u) : 0);
	slice2 = s->first_mb << 16;

	/* Poulsbo baseline FE uses seven explicit register/value pairs. */
	put_le32(output, 0, CMD_REGVALPAIR_WRITE | 7u);
	put_le32(output, 4, POULSBO_REGISTER_TAG | REG_ENTDEC_FE_CONTROL);
	put_le32(output, 8, 1u);
	put_le32(output, 12, POULSBO_REGISTER_TAG | REG_H264_FE_SPS0);
	put_le32(output, 16, sps0);
	put_le32(output, 20, POULSBO_REGISTER_TAG | REG_H264_FE_PPS0);
	put_le32(output, 24, pps0);
	put_le32(output, 28, POULSBO_REGISTER_TAG | REG_H264_FE_CUR_PIC0);
	put_le32(output, 32, cur_pic0);
	put_le32(output, 36, POULSBO_REGISTER_TAG | REG_H264_FE_SLICE0);
	put_le32(output, 40, slice0);
	put_le32(output, 44, POULSBO_REGISTER_TAG | REG_H264_FE_SLICE1);
	put_le32(output, 48, slice1);
	put_le32(output, 52, POULSBO_REGISTER_TAG | REG_H264_FE_SLICE2);
	put_le32(output, 56, slice2);
	return 0;
}

int
remesa_vaapi_msvdx_h264_baseline_backend_encode(
	const struct remesa_va_h264_frame *frame, VAProfile profile,
	size_t slice_index, uint8_t *output, size_t output_bytes,
	struct remesa_vaapi_msvdx_relocation *colocated_relocation)
{
	const struct remesa_va_h264_picture_info *p;
	const struct remesa_va_h264_slice_span *s;
	uint32_t width_mbs, height_mbs, slice_type, slice_qpy, long_term = 0;
	uint32_t sps0, pps0, cur_pic0, slice0, slice1;

	if (profile != REMESA_VA_PROFILE_H264_BASELINE)
		return -EOPNOTSUPP;
	if (!frame || !frame->slices || slice_index >= frame->slice_count ||
	    !output || output_bytes < REMESA_MSVDX_H264_BACKEND_STATE_MAX_SIZE ||
	    !colocated_relocation)
		return -EINVAL;
	p = &frame->picture;
	s = &frame->slices[slice_index];
	if ((p->width & 15u) || (p->height & 15u))
		return -EOPNOTSUPP;
	width_mbs = p->width / 16u;
	height_mbs = p->height / 16u;
	if (!width_mbs || !height_mbs || width_mbs > 128u || height_mbs > 128u ||
	    p->macroblocks != width_mbs * height_mbs || p->macroblocks > 8192u ||
	    s->first_mb >= p->macroblocks || slice_index > 0x3fffu ||
	    s->slice_type > 9 || s->active_l0 > 32 || s->active_l1 > 32)
		return -EOPNOTSUPP;
	slice_qpy = (uint32_t)(26 + p->pic_init_qp_minus26 + s->slice_qp_delta);
	if (slice_qpy > 51)
		return -EINVAL;
	switch (s->slice_type % 5u) {
	case 0: slice_type = 1; break;
	case 1: slice_type = 2; break;
	case 2: slice_type = 0; break;
	case 3: slice_type = 1; break;
	default: slice_type = 0; break;
	}
	for (unsigned i = 0; i < p->num_ref_frames; i++)
		if (!(p->references[i].flags & VA_PICTURE_H264_INVALID) &&
		    (p->references[i].flags & VA_PICTURE_H264_BOTTOM_FIELD))
			long_term |= 1u << i;

	/* Values and register order follow psb__H264_process_picture_param() and
	 * psb__H264_build_rendec_params() in the public PSB/MRST reference.
	 */
	sps0 = (1u << 18) | /* Baseline default matrix */
		((uint32_t)p->min_luma_bipred_size_8x8 << 11) |
		((uint32_t)p->direct_8x8_inference << 10) |
		(1u << 9) | (width_mbs - 1u);
	pps0 = ((uint32_t)(p->second_chroma_qp_index_offset & 0x1f) << 24) |
		((uint32_t)(p->chroma_qp_index_offset & 0x1f) << 16) |
		((uint32_t)p->weighted_bipred << 8) |
		((uint32_t)p->constrained_intra_pred << 1);
	cur_pic0 = ((height_mbs - 1u) << 8) |
		((uint32_t)p->reference_pic << 3);
	slice0 = ((uint32_t)s->direct_spatial_mv_pred << 31) |
		((uint32_t)s->deblocking_idc << 28) |
		((uint32_t)(s->slice_alpha_c0_offset_div2 & 0x0f) << 24) |
		((uint32_t)(s->slice_beta_offset_div2 & 0x0f) << 20) |
		(2u << 18) | (slice_type << 16) | (uint32_t)slice_index;
	slice1 = ((s->first_mb / width_mbs) << 24) |
		((s->first_mb % width_mbs) << 16) |
		(slice_qpy << 10) |
		(s->active_l1 ? (uint32_t)(s->active_l1 - 1u) << 5 : 0) |
		(s->active_l0 ? (uint32_t)(s->active_l0 - 1u) : 0);

	memset(output, 0, REMESA_MSVDX_H264_BACKEND_STATE_MAX_SIZE);
	/* Sequential writes: BE control followed by the H.264 registers. */
	put_le32(output, 0, rendec_write(REG_ENTDEC_BE_CONTROL, 1u));
	put_le32(output, 4, 1u); /* BE mode H.264, profile Baseline (0). */
	put_le32(output, 8, rendec_write(REG_H264_BE_SPS0, 7u));
	put_le32(output, 12, sps0);
	put_le32(output, 16, pps0);
	put_le32(output, 20, cur_pic0);
	put_le32(output, 24, slice0);
	put_le32(output, 28, slice1);
	/* Kernel patches this address to the job-owned colocated parameter BO. */
	put_le32(output, 32, 0);
	put_le32(output, 36, long_term);
	*colocated_relocation = (struct remesa_vaapi_msvdx_relocation) {
		.command_segment = REMESA_MSVDX_SEGMENT_BACKEND,
		.command_offset = 32,
		.source_bo_offset = 0,
		.source_bytes = ((p->macroblocks + 100u) * 128u + 4095u) & ~4095u,
		.resource_role = REMESA_MSVDX_RESOURCE_COLOCATED,
		.source_surface = frame->target,
	};
	return 0;
}

int
remesa_vaapi_msvdx_h264_baseline_output_encode(
	const struct remesa_va_h264_frame *frame, VAProfile profile,
	size_t slice_index, const struct remesa_va_surface_info *surface,
	uint8_t *output, size_t output_bytes,
	struct remesa_vaapi_msvdx_relocation *relocations,
	size_t relocation_capacity, size_t *relocation_count)
{
	const struct remesa_va_h264_picture_info *p;
	const struct remesa_va_h264_slice_span *s;
	uint32_t stride_mode, mode, slice_type, slice_params, weighted_denom;
	uint64_t required;

	if (profile != REMESA_VA_PROFILE_H264_BASELINE)
		return -EOPNOTSUPP;
	if (!frame || !frame->slices || slice_index >= frame->slice_count ||
	    !surface || !output || output_bytes < REMESA_MSVDX_H264_OUTPUT_STATE_SIZE ||
	    !relocations || relocation_capacity < REMESA_MSVDX_H264_OUTPUT_RELOCATIONS ||
	    !relocation_count)
		return -EINVAL;
	*relocation_count = 0;
	p = &frame->picture;
	s = &frame->slices[slice_index];
	if ((s->slice_type % 5u != 2u && s->slice_type % 5u != 0u) ||
	    (s->slice_type % 5u == 2u && (s->active_l0 || s->active_l1)) ||
	    (s->slice_type % 5u == 0u && (!p->num_ref_frames ||
						   p->weighted_bipred)) ||
	    (p->width & 15u) || (p->height & 15u) ||
	    surface->width != p->width || surface->height != p->height ||
	    surface->allocated_height != surface->height ||
	    surface->chroma_offset > UINT32_MAX || surface->bytes > UINT32_MAX ||
	    (surface->chroma_offset & 0xfffu))
		return -EOPNOTSUPP;
	stride_mode = legacy_stride_mode(p->width, surface->pitch);
	if (stride_mode == UINT32_MAX)
		return -EOPNOTSUPP;
	required = (uint64_t)surface->pitch * surface->allocated_height * 3u / 2u;
	if (surface->chroma_offset != (uint64_t)surface->pitch * surface->allocated_height ||
	    surface->bytes < required)
		return -EINVAL;
	if (s->slice_type > 9 || s->deblocking_idc > 2 ||
	    s->luma_log2_weight_denom > 7 || s->chroma_log2_weight_denom > 7)
		return -EINVAL;
	switch (s->slice_type % 5u) {
	case 0: slice_type = 1; break;
	case 1: slice_type = 2; break;
	case 2: slice_type = 0; break;
	case 3: slice_type = 1; break;
	default: slice_type = 0; break;
	}
	mode = (stride_mode << 24) | (1u << 16) | (1u << 12);
	weighted_denom = ((uint32_t)s->chroma_log2_weight_denom << 4) |
		s->luma_log2_weight_denom;
	slice_params = ((uint32_t)p->constrained_intra_pred << 23) |
		((uint32_t)(p->weighted_pred | (p->weighted_bipred << 1)) << 17) |
		((uint32_t)s->deblocking_idc << 12) |
		((uint32_t)(s->slice_alpha_c0_offset_div2 & 0x0f) << 8) |
		((uint32_t)(s->slice_beta_offset_div2 & 0x0f) << 4) |
		(2u << 2) | slice_type;

	memset(output, 0, REMESA_MSVDX_H264_OUTPUT_STATE_SIZE);
	/* DISPLAY_PICTURE_SIZE chunk: 10 data dwords, then SLICE_PARAMS. */
	put_le32(output, 0, rendec_write(0x1000u, 10u));
	put_le32(output, 4, ((p->height - 1u) << 12) | (p->width - 1u));
	put_le32(output, 8, ((p->height - 1u) << 12) | (p->width - 1u));
	put_le32(output, 12, mode);
	put_le32(output, 16, 0); /* Luma address relocation. */
	put_le32(output, 20, 0); /* Chroma address relocation. */
	put_le32(output, 24, 0); /* H.264 does not use the auxiliary MSB buffer. */
	put_le32(output, 28, 0); /* Intra reference-cache relocation. */
	put_le32(output, 32, (72u << 12) | 4u);
	put_le32(output, 36, 0); /* VC-1 intensity compensation is unused. */
	put_le32(output, 40, weighted_denom);
	put_le32(output, 44, rendec_write(0x1400u, 1u));
	put_le32(output, 48, slice_params);

	relocations[0] = (struct remesa_vaapi_msvdx_relocation) {
		.command_segment = REMESA_MSVDX_SEGMENT_OUTPUT,
		.command_offset = 16,
		.source_bo_offset = 0,
		.source_bytes = (uint32_t)surface->chroma_offset,
		.resource_role = REMESA_MSVDX_RESOURCE_CURRENT_SURFACE,
		.source_surface = frame->target,
	};
	relocations[1] = (struct remesa_vaapi_msvdx_relocation) {
		.command_segment = REMESA_MSVDX_SEGMENT_OUTPUT,
		.command_offset = 20,
		.source_bo_offset = (uint32_t)surface->chroma_offset,
		.source_bytes = (uint32_t)(surface->bytes - surface->chroma_offset),
		.resource_role = REMESA_MSVDX_RESOURCE_CURRENT_SURFACE,
		.source_surface = frame->target,
	};
	relocations[2] = (struct remesa_vaapi_msvdx_relocation) {
		.command_segment = REMESA_MSVDX_SEGMENT_OUTPUT,
		.command_offset = 28,
		.source_bo_offset = 0,
		.source_bytes = REMESA_MSVDX_H264_INTRA_CACHE_BYTES,
		.resource_role = REMESA_MSVDX_RESOURCE_INTRA_CACHE,
		.source_surface = VA_INVALID_SURFACE,
	};
	*relocation_count = REMESA_MSVDX_H264_OUTPUT_RELOCATIONS;
	return 0;
}

int
remesa_vaapi_msvdx_h264_baseline_weights_encode(
	const struct remesa_va_h264_frame *frame, VAProfile profile,
	size_t slice_index, uint8_t *output, size_t output_bytes,
	size_t *output_size)
{
	uint8_t temporary[REMESA_MSVDX_H264_WEIGHTED_STATE_SIZE] = {0};
	const struct remesa_va_h264_picture_info *p;
	const struct remesa_va_h264_slice_span *s;
	uint32_t luma_default, chroma_default;

	if (output_size)
		*output_size = 0;
	if (profile != REMESA_VA_PROFILE_H264_BASELINE)
		return -EOPNOTSUPP;
	if (!frame || !frame->slices || slice_index >= frame->slice_count ||
	    !output || !output_size)
		return -EINVAL;
	p = &frame->picture;
	s = &frame->slices[slice_index];
	if (!p->weighted_pred || s->slice_type % 5u == 2u)
		return 0;
	if (s->slice_type % 5u != 0u || p->weighted_bipred ||
	    !s->active_l0 || s->active_l0 > 32 ||
	    s->luma_log2_weight_denom > 7 || s->chroma_log2_weight_denom > 7)
		return -EOPNOTSUPP;
	if (output_bytes < sizeof(temporary))
		return -ENOSPC;
	luma_default = 1u << s->luma_log2_weight_denom;
	chroma_default = 1u << s->chroma_log2_weight_denom;
	put_le32(temporary, 0,
		 rendec_write(REG_H264_WEIGHTED_FACTORS_A, 64u));
	for (unsigned i = 0; i < s->active_l0; i++) {
		int32_t y = s->luma_weight_l0_flag ? s->luma_weight_l0[i] :
			(int32_t)luma_default;
		int32_t cb = s->chroma_weight_l0_flag ?
			s->chroma_weight_l0[i][0] : (int32_t)chroma_default;
		int32_t cr = s->chroma_weight_l0_flag ?
			s->chroma_weight_l0[i][1] : (int32_t)chroma_default;
		int32_t y_offset = s->luma_weight_l0_flag ?
			s->luma_offset_l0[i] : 0;
		int32_t cb_offset = s->chroma_weight_l0_flag ?
			s->chroma_offset_l0[i][0] : 0;
		int32_t cr_offset = s->chroma_weight_l0_flag ?
			s->chroma_offset_l0[i][1] : 0;
		uint32_t factors, offsets;

		if (y < -256 || y > 255 || cb < -256 || cb > 255 ||
		    cr < -256 || cr > 255 || y_offset < -128 || y_offset > 127 ||
		    cb_offset < -128 || cb_offset > 127 ||
		    cr_offset < -128 || cr_offset > 127)
			return -EINVAL;
		factors = ((uint32_t)cr & 0x1ffu) << 18 |
			((uint32_t)cb & 0x1ffu) << 9 |
			((uint32_t)y & 0x1ffu);
		offsets = ((uint32_t)cr_offset & 0xffu) << 16 |
			((uint32_t)cb_offset & 0xffu) << 8 |
			((uint32_t)y_offset & 0xffu);
		put_le32(temporary, 4u + i * 4u, factors);
		put_le32(temporary, 4u + 32u * 4u + i * 4u, offsets);
	}
	memcpy(output, temporary, sizeof(temporary));
	*output_size = sizeof(temporary);
	return 0;
}

static const struct remesa_vaapi_msvdx_surface_binding *
find_surface_binding(const struct remesa_vaapi_msvdx_surface_binding *bindings,
		     size_t binding_count, VASurfaceID id)
{
	for (size_t i = 0; i < binding_count; i++)
		if (bindings[i].id == id)
			return &bindings[i];
	return NULL;
}

static int
valid_reference_surface(const struct remesa_vaapi_msvdx_surface_binding *binding,
			const struct remesa_va_h264_picture_info *picture)
{
	uint64_t required;
	const struct remesa_va_surface_info *s = &binding->info;

	if (binding->id == VA_INVALID_SURFACE || !s->handle ||
	    s->width < picture->width || s->height < picture->height ||
	    s->allocated_height != s->height ||
	    legacy_stride_mode(s->width, s->pitch) == UINT32_MAX ||
	    s->chroma_offset != (uint64_t)s->pitch * s->height ||
	    s->chroma_offset > UINT32_MAX || s->bytes > UINT32_MAX ||
	    (s->chroma_offset & 0xfffu))
		return -EINVAL;
	required = (uint64_t)s->pitch * s->height * 3u / 2u;
	return s->bytes >= required ? 0 : -EINVAL;
}

int
remesa_vaapi_msvdx_h264_baseline_references_encode(
	const struct remesa_va_h264_frame *frame, VAProfile profile,
	size_t slice_index,
	const struct remesa_vaapi_msvdx_surface_binding *bindings,
	size_t binding_count, uint8_t *output, size_t output_bytes,
	struct remesa_vaapi_msvdx_relocation *relocations,
	size_t relocation_capacity, size_t *relocation_count,
	size_t *output_size)
{
	uint8_t temporary[REMESA_MSVDX_H264_REFS_STATE_MAX_SIZE];
	struct remesa_vaapi_msvdx_relocation staged_relocations[
		REMESA_MSVDX_H264_REFS_RELOCATIONS_MAX];
	const struct remesa_va_h264_picture_info *p;
	const struct remesa_va_h264_slice_span *s;
	bool used[REMESA_VA_H264_MAX_REFS] = {false};
	size_t list_words, total_bytes, rel_count = 0, offset;
	unsigned num_refs;

	if (profile != REMESA_VA_PROFILE_H264_BASELINE)
		return -EOPNOTSUPP;
	if (!frame || !frame->slices || slice_index >= frame->slice_count ||
	    !bindings || !binding_count ||
	    binding_count > REMESA_MSVDX_H264_REF_BINDINGS_MAX ||
	    !output || !relocations || !relocation_count || !output_size)
		return -EINVAL;
	*relocation_count = 0;
	*output_size = 0;
	p = &frame->picture;
	s = &frame->slices[slice_index];
	num_refs = p->num_ref_frames;
	if (!num_refs || num_refs > REMESA_VA_H264_MAX_REFS ||
	    s->slice_type % 5u != 0 || !s->active_l0 || s->active_l0 > 32 ||
	    s->active_l1 || (p->width & 15u) || (p->height & 15u))
		return -EOPNOTSUPP;
	for (size_t i = 0; i < binding_count; i++) {
		if (bindings[i].id == VA_INVALID_SURFACE)
			return -EINVAL;
		for (size_t j = 0; j < i; j++)
			if (bindings[i].id == bindings[j].id)
				return -EINVAL;
	}
	for (unsigned i = 0; i < s->active_l0; i++) {
		uint8_t dpb = s->ref_l0_dpb_index[i];
		if (dpb >= num_refs ||
		    (p->references[dpb].flags & VA_PICTURE_H264_INVALID) ||
		    (p->references[dpb].flags & VA_PICTURE_H264_NON_EXISTING))
			return -EINVAL;
		used[dpb] = true;
	}
	for (unsigned i = 0; i < num_refs; i++) {
		uint32_t flags = p->references[i].flags;
		if (flags & VA_PICTURE_H264_INVALID) {
			if (used[i])
				return -EINVAL;
			continue;
		}
		if (flags & VA_PICTURE_H264_NON_EXISTING)
			return -EOPNOTSUPP;
		if ((flags & (VA_PICTURE_H264_TOP_FIELD |
			      VA_PICTURE_H264_BOTTOM_FIELD)) ||
		    !(flags & (VA_PICTURE_H264_SHORT_TERM_REFERENCE |
			       VA_PICTURE_H264_LONG_TERM_REFERENCE)) ||
		    p->references[i].surface == VA_INVALID_SURFACE ||
		    p->references[i].surface == p->current_surface)
			return -EINVAL;
		if (used[i]) {
			const struct remesa_vaapi_msvdx_surface_binding *binding =
				find_surface_binding(bindings, binding_count,
						     p->references[i].surface);
			if (!binding || valid_reference_surface(binding, p))
				return -EINVAL;
		}
	}
	list_words = (s->active_l0 + 3u) / 4u;
	total_bytes = 8u + list_words * 4u + num_refs * 8u;
	if (total_bytes > sizeof(temporary))
		return -EOVERFLOW;
	if (output_bytes < total_bytes || relocation_capacity < 2u * num_refs)
		return -ENOSPC;

	memset(temporary, 0, total_bytes);
	put_le32(temporary, 0, rendec_write(0x0b3cu, (unsigned)list_words));
	for (size_t w = 0; w < list_words; w++) {
		uint32_t packed = 0xffffffffu;
		for (unsigned lane = 0; lane < 4; lane++) {
			unsigned list_index = (unsigned)(w * 4u + lane);
			if (list_index >= s->active_l0)
				break;
			uint8_t dpb = s->ref_l0_dpb_index[list_index];
			uint32_t picture_index = dpb |
				((p->references[dpb].flags & VA_PICTURE_H264_BOTTOM_FIELD) ? 0x80u : 0u);
			packed = (packed & ~(0xffu << (lane * 8u))) |
				(picture_index << (lane * 8u));
		}
		put_le32(temporary, 4u + w * 4u, packed);
	}
	offset = 4u + list_words * 4u;
	put_le32(temporary, offset, rendec_write(0x1100u, 2u * num_refs));
	offset += 4u;
	for (unsigned i = 0; i < num_refs; i++) {
		if (!used[i]) {
			put_le32(temporary, offset, 0xdeadbeefu);
			put_le32(temporary, offset + 4u, 0xdeadbeefu);
		} else {
			VASurfaceID surface = p->references[i].surface;
			const struct remesa_vaapi_msvdx_surface_binding *binding =
				find_surface_binding(bindings, binding_count, surface);
			put_le32(temporary, offset, 0);
			put_le32(temporary, offset + 4u, 0);
			staged_relocations[rel_count++] =
				(struct remesa_vaapi_msvdx_relocation) {
					.command_segment = REMESA_MSVDX_SEGMENT_REFERENCES,
					.command_offset = (uint32_t)offset,
					.source_bo_offset = 0,
					.source_bytes = (uint32_t)binding->info.chroma_offset,
					.resource_role = REMESA_MSVDX_RESOURCE_REFERENCE_SURFACE,
					.source_surface = surface,
				};
			staged_relocations[rel_count++] =
				(struct remesa_vaapi_msvdx_relocation) {
					.command_segment = REMESA_MSVDX_SEGMENT_REFERENCES,
					.command_offset = (uint32_t)(offset + 4u),
					.source_bo_offset = (uint32_t)binding->info.chroma_offset,
					.source_bytes = (uint32_t)(binding->info.bytes -
								 binding->info.chroma_offset),
					.resource_role = REMESA_MSVDX_RESOURCE_REFERENCE_SURFACE,
					.source_surface = surface,
				};
		}
		offset += 8u;
	}
	memcpy(output, temporary, total_bytes);
	memcpy(relocations, staged_relocations, rel_count * sizeof(*relocations));
	*relocation_count = rel_count;
	*output_size = total_bytes;
	return 0;
}
