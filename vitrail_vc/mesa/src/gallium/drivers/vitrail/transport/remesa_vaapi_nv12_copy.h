/* SPDX-License-Identifier: MIT */
#ifndef REMESA_VAAPI_NV12_COPY_H
#define REMESA_VAAPI_NV12_COPY_H

#include <stddef.h>
#include <stdint.h>

/* Copy an even-aligned NV12 rectangle into a linear NV12 image buffer.
 * Destination padding and pixels outside the copied rectangle are zeroed.
 */
int remesa_vaapi_nv12_copy_rect(
	const void *source, size_t source_bytes,
	uint32_t source_width, uint32_t source_height, uint32_t source_pitch,
	uint64_t source_chroma_offset,
	void *destination, size_t destination_bytes,
	uint32_t destination_width, uint32_t destination_height,
	uint32_t destination_pitch, uint64_t destination_chroma_offset,
	uint32_t x, uint32_t y, uint32_t width, uint32_t height);

#endif
