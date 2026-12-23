/* SPDX-License-Identifier: MIT */
#include "remesa_vaapi_h264_frame.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

int
remesa_va_h264_frame_build(
	VASurfaceID target,
	const VAPictureParameterBufferH264 *picture, size_t picture_bytes,
	const VAIQMatrixBufferH264 *iq_matrix, size_t iq_matrix_bytes,
	const VASliceParameterBufferH264 *slices, size_t slice_count,
	const void *bitstream, size_t bitstream_bytes,
	struct remesa_va_h264_frame *out)
{
	struct remesa_va_h264_frame frame = {0};
	int error;

	if (!out || out->slices || out->bitstream || out->slice_count ||
	    out->bitstream_bytes || out->target || out->has_iq_matrix ||
	    picture_bytes != sizeof(*picture) || !picture ||
	    !slices || !slice_count || slice_count > REMESA_VA_H264_MAX_SLICES ||
	    !bitstream || !bitstream_bytes ||
	    bitstream_bytes > REMESA_VA_H264_MAX_BITSTREAM ||
	    (iq_matrix_bytes && (!iq_matrix || iq_matrix_bytes != sizeof(*iq_matrix))) ||
	    (!iq_matrix_bytes && iq_matrix))
		return -EINVAL;
	error = remesa_va_h264_validate_picture(picture, &frame.picture);
	if (error)
		return error;
	if (picture->CurrPic.picture_id != target)
		return -EINVAL;
	if (iq_matrix) {
		error = remesa_va_h264_validate_iq_matrix(iq_matrix);
		if (error)
			return error;
		frame.iq_matrix = *iq_matrix;
		frame.has_iq_matrix = 1;
	}
	frame.slices = calloc(slice_count, sizeof(*frame.slices));
	frame.bitstream = malloc(bitstream_bytes);
	if (!frame.slices || !frame.bitstream) {
		remesa_va_h264_frame_destroy(&frame);
		return -ENOMEM;
	}
	error = remesa_va_h264_validate_slices(picture, slices, slice_count,
					       bitstream_bytes, frame.slices,
					       slice_count);
	if (error) {
		remesa_va_h264_frame_destroy(&frame);
		return error;
	}
	memcpy(frame.bitstream, bitstream, bitstream_bytes);
	frame.target = target;
	frame.slice_count = slice_count;
	frame.bitstream_bytes = bitstream_bytes;
	*out = frame;
	return 0;
}

void
remesa_va_h264_frame_destroy(struct remesa_va_h264_frame *frame)
{
	if (!frame)
		return;
	if (frame->bitstream &&
	    frame->bitstream_bytes <= REMESA_VA_H264_MAX_BITSTREAM) {
		memset(frame->bitstream, 0, frame->bitstream_bytes);
		free(frame->bitstream);
	}
	free(frame->slices);
	memset(frame, 0, sizeof(*frame));
}
