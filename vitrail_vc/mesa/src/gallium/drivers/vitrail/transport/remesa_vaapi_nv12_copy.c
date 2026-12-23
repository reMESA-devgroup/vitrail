/* SPDX-License-Identifier: MIT */
#include "remesa_vaapi_nv12_copy.h"

#include <errno.h>
#include <stdint.h>
#include <string.h>

static int
buffer_end(const void *buffer, size_t bytes, uintptr_t *start, uintptr_t *end)
{
	uintptr_t address = (uintptr_t)buffer;

	if (!buffer || !bytes || bytes > UINTPTR_MAX - address)
		return -EINVAL;
	*start = address;
	*end = address + bytes;
	return 0;
}

int
remesa_vaapi_nv12_copy_rect(
	const void *source, size_t source_bytes,
	uint32_t source_width, uint32_t source_height, uint32_t source_pitch,
	uint64_t source_chroma_offset,
	void *destination, size_t destination_bytes,
	uint32_t destination_width, uint32_t destination_height,
	uint32_t destination_pitch, uint64_t destination_chroma_offset,
	uint32_t x, uint32_t y, uint32_t width, uint32_t height)
{
	const uint8_t *src = source;
	uint8_t *dst = destination;
	uint64_t src_y_end, src_uv_end, dst_y_end, dst_uv_end;
	uint64_t src_uv_row, dst_uv_row;
	uintptr_t src_start, src_end, dst_start, dst_end;
	uint32_t row;

	if (!source || !destination || !source_bytes || !destination_bytes ||
	    !source_width || !source_height || !destination_width ||
	    !destination_height || !width || !height ||
	    (source_width | source_height | destination_width |
	     destination_height | x | y | width | height) & 1u ||
	    source_pitch < source_width || destination_pitch < destination_width ||
	    (uint64_t)x + width > source_width ||
	    (uint64_t)y + height > source_height ||
	    width > destination_width || height > destination_height)
		return -EINVAL;
	if (source_chroma_offset < (uint64_t)source_pitch * source_height ||
	    destination_chroma_offset <
		(uint64_t)destination_pitch * destination_height)
		return -EINVAL;
	src_y_end = (uint64_t)(y + height - 1u) * source_pitch + x + width;
	src_uv_row = (uint64_t)(y / 2u + height / 2u - 1u) * source_pitch;
	dst_uv_row = (uint64_t)(height / 2u - 1u) * destination_pitch;
	if (source_chroma_offset > UINT64_MAX - src_uv_row - x - width ||
	    destination_chroma_offset >
		UINT64_MAX - dst_uv_row - width)
		return -EOVERFLOW;
	src_uv_end = source_chroma_offset + src_uv_row + x + width;
	dst_y_end = (uint64_t)(height - 1u) * destination_pitch + width;
	dst_uv_end = destination_chroma_offset + dst_uv_row + width;
	if (src_y_end > source_chroma_offset || src_uv_end > source_bytes ||
	    dst_y_end > destination_chroma_offset || dst_uv_end > destination_bytes)
		return -ERANGE;
	if (buffer_end(source, source_bytes, &src_start, &src_end) ||
	    buffer_end(destination, destination_bytes, &dst_start, &dst_end))
		return -EINVAL;
	if (src_start < dst_end && dst_start < src_end)
		return -EINVAL;

	memset(dst, 0, destination_bytes);
	for (row = 0; row < height; row++)
		memcpy(dst + (size_t)row * destination_pitch,
		       src + (size_t)(y + row) * source_pitch + x, width);
	for (row = 0; row < height / 2u; row++)
		memcpy(dst + destination_chroma_offset +
		       (size_t)row * destination_pitch,
		       src + source_chroma_offset +
		       (size_t)(y / 2u + row) * source_pitch + x, width);
	return 0;
}
