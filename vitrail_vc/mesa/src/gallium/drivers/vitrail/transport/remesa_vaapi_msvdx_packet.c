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
#include "remesa_vaapi_msvdx_packet.h"

#include <errno.h>
#include <stdbool.h>
#include <string.h>

/* H.264 command values follow the MIT-licensed Intel/Imagination
 * psb_video MRST implementation (psb_H264.c, psb_cmdbuf.c; 2011 AOSP tree).
 * Their use here does not establish that the MRST register generation is
 * identical to Poulsbo; that mapping still needs independent validation.
 */

enum {
	MSG_SIZE_OFFSET = 0,
	MSG_ID_OFFSET = 1,
	BUFFER_SIZE_OFFSET = 2,
	MMU_PTD_OFFSET = 4,
	LLDMA_ADDRESS_OFFSET = 8,
	CONTEXT_OFFSET = 12,
	FENCE_OFFSET = 16,
	OPERATING_MODE_OFFSET = 20,
	FIRST_MB_OFFSET = 24,
	LAST_MB_OFFSET = 26,
	FLAGS_OFFSET = 28,
	CMD_SR_SETUP = 0xb0000000u,
	CMD_BITSTREAM_DMA = 0xa0000000u,
	CMD_BITSTREAM_DMA_SIZE_MASK = 0x0000ffffu,
};

static void
put_le16(uint8_t *output, size_t offset, uint16_t value)
{
	output[offset] = (uint8_t)value;
	output[offset + 1] = (uint8_t)(value >> 8);
}

static void
put_le32(uint8_t *output, size_t offset, uint32_t value)
{
	output[offset] = (uint8_t)value;
	output[offset + 1] = (uint8_t)(value >> 8);
	output[offset + 2] = (uint8_t)(value >> 16);
	output[offset + 3] = (uint8_t)(value >> 24);
}

static int
fits_u32(uint32_t value, unsigned bits)
{
	return bits == 32 || value < (1u << bits);
}

int
remesa_vaapi_msvdx_render_message_encode(
	uint8_t *output, size_t output_bytes,
	uint32_t command_gpu_address, uint32_t command_bytes,
	uint32_t context, uint32_t operating_mode,
	uint16_t first_macroblock, uint16_t last_macroblock,
	uint32_t flags)
{
	if (!output || output_bytes < REMESA_MSVDX_RENDER_MESSAGE_SIZE ||
	    !command_gpu_address || (command_gpu_address & 3u) ||
	    !command_bytes ||
	    command_bytes > REMESA_MSVDX_RENDER_BUFFER_SIZE_MAX_BYTES ||
	    (command_bytes & 3u) ||
	    (uint64_t)command_gpu_address + command_bytes >
		UINT64_C(0x100000000) ||
	    first_macroblock > last_macroblock)
		return -EINVAL;

	memset(output, 0, REMESA_MSVDX_RENDER_MESSAGE_SIZE);
	output[MSG_SIZE_OFFSET] = REMESA_MSVDX_RENDER_MESSAGE_SIZE;
	output[MSG_ID_OFFSET] = REMESA_MSVDX_RENDER_MESSAGE_ID;
	/* Firmware encodes this field in dwords, not bytes. */
	put_le16(output, BUFFER_SIZE_OFFSET, (uint16_t)(command_bytes / 4u));
	/* MMUPTD_OFFSET and FENCE_OFFSET remain zero for kernel patching. */
	put_le32(output, LLDMA_ADDRESS_OFFSET, command_gpu_address);
	put_le32(output, CONTEXT_OFFSET, context);
	put_le32(output, OPERATING_MODE_OFFSET, operating_mode);
	put_le16(output, FIRST_MB_OFFSET, first_macroblock);
	put_le16(output, LAST_MB_OFFSET, last_macroblock);
	put_le32(output, FLAGS_OFFSET, flags);
	return 0;
}
int
remesa_vaapi_msvdx_h264_slice_commands_encode(
	uint8_t *output, size_t output_bytes,
	uint32_t source_bo_offset, uint32_t slice_data_bytes,
	uint32_t bit_offset, uint32_t flags,
	struct remesa_vaapi_msvdx_relocation *relocation)
{
	if (!output || output_bytes < REMESA_MSVDX_H264_SLICE_COMMAND_SIZE ||
	    !relocation || !slice_data_bytes ||
	    slice_data_bytes > CMD_BITSTREAM_DMA_SIZE_MASK ||
	    (uint64_t)bit_offset >= (uint64_t)slice_data_bytes * 8u ||
	    source_bo_offset > UINT32_MAX - slice_data_bytes ||
	    (flags & ~REMESA_MSVDX_H264_SLICE_RBDU_EXTRACTION))
		return -EINVAL;

	memset(output, 0, REMESA_MSVDX_H264_SLICE_COMMAND_SIZE);
	put_le32(output, 0, CMD_SR_SETUP | flags);
	put_le32(output, 4, bit_offset);
	put_le32(output, 8, slice_data_bytes);
	/* Kernel inserts the private descriptor address into this opcode. */
	put_le32(output, 12, CMD_BITSTREAM_DMA);
	*relocation = (struct remesa_vaapi_msvdx_relocation) {
		.command_segment = REMESA_MSVDX_SEGMENT_PRELOAD_LLDMA,
		.command_offset = REMESA_MSVDX_H264_SLICE_RELOCATION_OFFSET,
		.source_bo_offset = source_bo_offset,
		.source_bytes = slice_data_bytes,
		.resource_role = REMESA_MSVDX_RESOURCE_BITSTREAM,
		.source_surface = VA_INVALID_SURFACE,
	};
	return 0;
}

int
remesa_vaapi_msvdx_relocation_validate(
	const uint8_t *command, size_t command_bytes,
	enum remesa_vaapi_msvdx_command_segment command_segment,
	const struct remesa_vaapi_msvdx_relocation *relocation,
	uint64_t source_bo_bytes)
{
	bool needs_surface;
	uint32_t value;

	if (!command || !relocation || relocation->command_segment != command_segment ||
	    relocation->source_bytes == 0 ||
	    (relocation->command_offset & 3u) || command_bytes < sizeof(uint32_t) ||
	    relocation->command_offset > command_bytes - sizeof(uint32_t) ||
	    (uint64_t)relocation->source_bo_offset + relocation->source_bytes >
		UINT64_C(0x100000000) ||
	    relocation->source_bo_offset > source_bo_bytes ||
	    relocation->source_bytes > source_bo_bytes - relocation->source_bo_offset)
		return -EINVAL;

	switch (relocation->resource_role) {
	case REMESA_MSVDX_RESOURCE_BITSTREAM:
		if (command_segment != REMESA_MSVDX_SEGMENT_PRELOAD_LLDMA ||
		    relocation->command_offset != REMESA_MSVDX_H264_SLICE_RELOCATION_OFFSET)
			return -EINVAL;
		needs_surface = false;
		break;
	case REMESA_MSVDX_RESOURCE_H264_VLC_TABLE:
		if (command_segment != REMESA_MSVDX_SEGMENT_PRELOAD_LLDMA ||
		    relocation->command_offset != REMESA_MSVDX_H264_VLC_RELOCATION_OFFSET)
			return -EINVAL;
		needs_surface = false;
		break;
	case REMESA_MSVDX_RESOURCE_PRELOAD:
		if (command_segment != REMESA_MSVDX_SEGMENT_PRELOAD_LLDMA)
			return -EINVAL;
		needs_surface = false;
		break;
	case REMESA_MSVDX_RESOURCE_LLDMA_DESCRIPTOR:
		if (command_segment != REMESA_MSVDX_SEGMENT_RENDER_HEADER)
			return -EINVAL;
		needs_surface = false;
		break;
	case REMESA_MSVDX_RESOURCE_INTRA_CACHE:
		if (command_segment != REMESA_MSVDX_SEGMENT_OUTPUT)
			return -EINVAL;
		needs_surface = false;
		break;
	case REMESA_MSVDX_RESOURCE_COLOCATED:
		if (command_segment != REMESA_MSVDX_SEGMENT_BACKEND)
			return -EINVAL;
		needs_surface = true;
		break;
	case REMESA_MSVDX_RESOURCE_CURRENT_SURFACE:
		if (command_segment != REMESA_MSVDX_SEGMENT_OUTPUT)
			return -EINVAL;
		needs_surface = true;
		break;
	case REMESA_MSVDX_RESOURCE_REFERENCE_SURFACE:
		if (command_segment != REMESA_MSVDX_SEGMENT_REFERENCES)
			return -EINVAL;
		needs_surface = true;
		break;
	default:
		return -EINVAL;
	}
	if (needs_surface == (relocation->source_surface == VA_INVALID_SURFACE))
		return -EINVAL;

	value = (uint32_t)command[relocation->command_offset] |
		((uint32_t)command[relocation->command_offset + 1u] << 8) |
		((uint32_t)command[relocation->command_offset + 2u] << 16) |
		((uint32_t)command[relocation->command_offset + 3u] << 24);
	return value == 0 ? 0 : -EINVAL;
}

int
remesa_vaapi_msvdx_lldma_descriptor_encode(
	uint8_t *output, size_t output_bytes,
	const struct remesa_vaapi_msvdx_lldma_descriptor *d)
{
	uint32_t word0, word1, word3, word4, word5, word7;

	if (!output || output_bytes < REMESA_MSVDX_LLDMA_DESCRIPTOR_SIZE || !d ||
	    !d->transfer_length || (d->peripheral_address & 3u) ||
	    (d->source_address & 3u) ||
	    (d->next_descriptor_address & 15u) ||
	    d->next_descriptor_address > 0xfffffff0u ||
	    !fits_u32(d->peripheral_width, 2) || d->direction > 1 ||
	    d->peripheral_increment > 1 ||
	    !fits_u32(d->peripheral_increment_size, 2) || d->byte_swap > 1 ||
	    !fits_u32(d->access_delay, 3) || !fits_u32(d->burst, 3) ||
	    !fits_u32(d->external_address, 4) || d->mode_2d > 1 ||
	    !fits_u32(d->repeat_count, 11) || !fits_u32(d->row_length, 10) ||
	    !fits_u32(d->line_add_offset, 10) ||
	    (!d->mode_2d && (d->repeat_count || d->row_length || d->line_add_offset)))
		return -EINVAL;

	word0 = (uint32_t)d->byte_swap << 31 |
		(uint32_t)d->direction << 30 |
		(uint32_t)d->peripheral_width << 28;
	/* LLDMA DW1: LEN[15:0], INCR[16], PI[18:17], LIST_FIN[31]. */
	word1 = (uint32_t)d->transfer_length |
		(uint32_t)d->peripheral_increment << 16 |
		(uint32_t)d->peripheral_increment_size << 17;
	if (!d->next_descriptor_address)
		word1 |= 1u << 31;
	word3 = (uint32_t)d->access_delay << 29 |
		(uint32_t)d->burst << 26 |
		d->external_address;
	word4 = (uint32_t)d->mode_2d << 16 | d->repeat_count;
	word5 = (uint32_t)d->line_add_offset << 16 | d->row_length;
	word7 = d->next_descriptor_address >> 4;

	memset(output, 0, REMESA_MSVDX_LLDMA_DESCRIPTOR_SIZE);
	put_le32(output, 0, word0);
	put_le32(output, 4, word1);
	put_le32(output, 8, d->peripheral_address);
	put_le32(output, 12, word3);
	put_le32(output, 16, word4);
	put_le32(output, 20, word5);
	put_le32(output, 24, d->source_address);
	put_le32(output, 28, word7);
	return 0;
}

int
remesa_vaapi_msvdx_h264_preload_descriptors_encode(
	uint8_t *output, size_t output_bytes,
	struct remesa_vaapi_msvdx_relocation relocations[2])
{
	uint8_t temporary[2 * REMESA_MSVDX_LLDMA_DESCRIPTOR_SIZE];
	struct remesa_vaapi_msvdx_lldma_descriptor descriptor = {
		.peripheral_address = 0x350u, /* MTX_CORE_CR_MTX_SYSC_CDMAT */
		.source_address = 0,
		.next_descriptor_address = 0,
		.transfer_length = REMESA_MSVDX_H264_PRELOAD_BYTES / 4u,
		.peripheral_width = 0, /* 32-bit */
		.direction = 1, /* MTX to host: save */
		.peripheral_increment = 0,
		.peripheral_increment_size = 2, /* DMA_PERIPH_INCR_1 */
		.byte_swap = 0,
		.access_delay = 0,
		.burst = 1,
		.external_address = 1, /* MMU group 1 */
		.mode_2d = 0,
	};
	struct remesa_vaapi_msvdx_relocation staged[2] = {
		{
			.command_segment = REMESA_MSVDX_SEGMENT_PRELOAD_LLDMA,
			.command_offset = 24,
			.source_bo_offset = 0,
			.source_bytes = REMESA_MSVDX_H264_PRELOAD_BYTES,
			.resource_role = REMESA_MSVDX_RESOURCE_PRELOAD,
			.source_surface = VA_INVALID_SURFACE,
		},
		{
			.command_segment = REMESA_MSVDX_SEGMENT_PRELOAD_LLDMA,
			.command_offset = REMESA_MSVDX_LLDMA_DESCRIPTOR_SIZE + 24u,
			.source_bo_offset = 0,
			.source_bytes = REMESA_MSVDX_H264_PRELOAD_BYTES,
			.resource_role = REMESA_MSVDX_RESOURCE_PRELOAD,
			.source_surface = VA_INVALID_SURFACE,
		},
	};
	int error;

	if (!output || !relocations || output_bytes < sizeof(temporary))
		return -EINVAL;
	memset(temporary, 0, sizeof(temporary));
	error = remesa_vaapi_msvdx_lldma_descriptor_encode(
		temporary, REMESA_MSVDX_LLDMA_DESCRIPTOR_SIZE, &descriptor);
	if (error)
		return error;
	descriptor.direction = 0; /* host to MTX: restore */
	error = remesa_vaapi_msvdx_lldma_descriptor_encode(
		temporary + REMESA_MSVDX_LLDMA_DESCRIPTOR_SIZE,
		REMESA_MSVDX_LLDMA_DESCRIPTOR_SIZE, &descriptor);
	if (error)
		return error;
	memcpy(output, temporary, sizeof(temporary));
	memcpy(relocations, staged, sizeof(staged));
	return 0;
}
