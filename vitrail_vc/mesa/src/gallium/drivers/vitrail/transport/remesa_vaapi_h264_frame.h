/* SPDX-License-Identifier: MIT */
#ifndef REMESA_VAAPI_H264_FRAME_H
#define REMESA_VAAPI_H264_FRAME_H

#include "remesa_vaapi_h264.h"

#define REMESA_VA_H264_MAX_BITSTREAM (16u * 1024u * 1024u)

/* Immutable owned snapshot of one VA Begin/Render/End H.264 picture. */
struct remesa_va_h264_frame {
	VASurfaceID target;
	struct remesa_va_h264_picture_info picture;
	VAIQMatrixBufferH264 iq_matrix;
	int has_iq_matrix;
	struct remesa_va_h264_slice_span *slices;
	size_t slice_count;
	uint8_t *bitstream;
	size_t bitstream_bytes;
};

int remesa_va_h264_frame_build(
	VASurfaceID target,
	const VAPictureParameterBufferH264 *picture, size_t picture_bytes,
	const VAIQMatrixBufferH264 *iq_matrix, size_t iq_matrix_bytes,
	const VASliceParameterBufferH264 *slices, size_t slice_count,
	const void *bitstream, size_t bitstream_bytes,
	struct remesa_va_h264_frame *out);
void remesa_va_h264_frame_destroy(struct remesa_va_h264_frame *frame);

#endif
