/* SPDX-License-Identifier: MIT */
#ifndef REMESA_VAAPI_MSVDX_PACKET_H
#define REMESA_VAAPI_MSVDX_PACKET_H

#include <stddef.h>
#include <stdint.h>
#include <va/va.h>

#define REMESA_MSVDX_H264_COMMAND_AREA_BYTES 0x3000u
#define REMESA_MSVDX_H264_LLDMA_AREA_OFFSET REMESA_MSVDX_H264_COMMAND_AREA_BYTES
#define REMESA_MSVDX_H264_LLDMA_AREA_BYTES 0x2000u
#define REMESA_MSVDX_H264_COMMAND_BUFFER_BYTES \
	(REMESA_MSVDX_H264_COMMAND_AREA_BYTES + REMESA_MSVDX_H264_LLDMA_AREA_BYTES)
#define REMESA_MSVDX_RENDER_MESSAGE_SIZE 32u
#define REMESA_MSVDX_RENDER_MESSAGE_ID 0x81u
#define REMESA_MSVDX_RENDER_BUFFER_SIZE_MAX_BYTES \
	(REMESA_MSVDX_H264_COMMAND_AREA_BYTES - 4u)
#define REMESA_MSVDX_H264_SLICE_COMMAND_SIZE 16u
#define REMESA_MSVDX_H264_SLICE_RELOCATION_OFFSET 120u
#define REMESA_MSVDX_H264_VLC_RELOCATION_OFFSET 88u
#define REMESA_MSVDX_H264_DMA_DESCRIPTORS_BYTES 128u
#define REMESA_MSVDX_H264_SLICE_RBDU_EXTRACTION 0x00000001u
#define REMESA_MSVDX_LLDMA_DESCRIPTOR_SIZE 32u
#define REMESA_MSVDX_H264_PRELOAD_BYTES 408u

enum remesa_vaapi_msvdx_resource_role {
	REMESA_MSVDX_RESOURCE_BITSTREAM = 1,
	REMESA_MSVDX_RESOURCE_CURRENT_SURFACE = 2,
	REMESA_MSVDX_RESOURCE_COLOCATED = 3,
	REMESA_MSVDX_RESOURCE_INTRA_CACHE = 4,
	REMESA_MSVDX_RESOURCE_REFERENCE_SURFACE = 5,
	REMESA_MSVDX_RESOURCE_H264_VLC_TABLE = 6,
	REMESA_MSVDX_RESOURCE_PRELOAD = 7,
	REMESA_MSVDX_RESOURCE_LLDMA_DESCRIPTOR = 8,
	REMESA_MSVDX_RESOURCE_COMMAND_BUFFER = 9,
};

enum remesa_vaapi_msvdx_command_segment {
	REMESA_MSVDX_SEGMENT_LLDMA = 1,
	REMESA_MSVDX_SEGMENT_BACKEND = 2,
	REMESA_MSVDX_SEGMENT_REFERENCES = 3,
	REMESA_MSVDX_SEGMENT_OUTPUT = 4,
	REMESA_MSVDX_SEGMENT_SLICE = 5,
	REMESA_MSVDX_SEGMENT_RENDER_HEADER = 6,
	REMESA_MSVDX_SEGMENT_PRELOAD_LLDMA = 7,
	REMESA_MSVDX_SEGMENT_VLC_SETUP = 8,
	REMESA_MSVDX_SEGMENT_FRONTEND = 9,
	REMESA_MSVDX_SEGMENT_WEIGHTED = 10,
	REMESA_MSVDX_SEGMENT_COMPLETION = 11,
};

struct remesa_vaapi_msvdx_relocation {
	uint32_t command_segment;
	uint32_t command_offset;
	uint32_t source_bo_offset;
	/* Exact byte span consumed by this command, for kernel range checks. */
	uint32_t source_bytes;
	uint32_t resource_role;
	VASurfaceID source_surface;
};

struct remesa_vaapi_msvdx_lldma_descriptor {
	uint32_t peripheral_address;
	uint32_t source_address;
	uint32_t next_descriptor_address;
	uint16_t transfer_length;
	uint16_t repeat_count;
	uint16_t row_length;
	uint16_t line_add_offset;
	uint8_t peripheral_width;
	uint8_t direction;
	uint8_t peripheral_increment;
	uint8_t peripheral_increment_size;
	uint8_t byte_swap;
	uint8_t access_delay;
	uint8_t burst;
	uint8_t external_address;
	uint8_t mode_2d;
};

/* Encode the legacy 32-byte VA_MSGID_RENDER envelope. The kernel owns the
 * MMUPTD and fence words and will patch them before submission. This function
 * does not encode the H.264 command stream or authorize a hardware submit.
 */
int remesa_vaapi_msvdx_render_message_encode(
	uint8_t *output, size_t output_bytes,
	uint32_t command_gpu_address, uint32_t command_bytes,
	uint32_t context, uint32_t operating_mode,
	uint16_t first_macroblock, uint16_t last_macroblock,
	uint32_t flags);

/* Encode the public PSB H.264 SR_SETUP + BITSTREAM_DMA command pair. The
 * final dword is a zero placeholder; the kernel must apply the returned BO
 * relocation after validating the source range and owning the source object.
 */
int remesa_vaapi_msvdx_h264_slice_commands_encode(
	uint8_t *output, size_t output_bytes,
	uint32_t source_bo_offset, uint32_t slice_data_bytes,
	uint32_t bit_offset, uint32_t flags,
	struct remesa_vaapi_msvdx_relocation *relocation);

/* Validate a typed zero-placeholder relocation against its command bytes and
 * the already-resolved source BO size. This is a userspace preflight only;
 * the kernel must repeat validation against its own GEM object references.
 */
int remesa_vaapi_msvdx_relocation_validate(
	const uint8_t *command, size_t command_bytes,
	enum remesa_vaapi_msvdx_command_segment command_segment,
	const struct remesa_vaapi_msvdx_relocation *relocation,
	uint64_t source_bo_bytes);

/* Encode one public 8-word MSVDX DMAC linked-list entry in little endian.
 * Addresses are device virtual addresses; the kernel must resolve and retain
 * their backing objects before any descriptor is submitted.
 */
int remesa_vaapi_msvdx_lldma_descriptor_encode(
	uint8_t *output, size_t output_bytes,
	const struct remesa_vaapi_msvdx_lldma_descriptor *descriptor);

/* Encode the H.264 preload save/restore DMA descriptors. Both descriptors
 * refer to one 408-byte per-context preload BO owned by the kernel job.
 */
int remesa_vaapi_msvdx_h264_preload_descriptors_encode(
	uint8_t *output, size_t output_bytes,
	struct remesa_vaapi_msvdx_relocation relocations[2]);

#endif
