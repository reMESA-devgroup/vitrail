/* SPDX-License-Identifier: MIT */
#ifndef REMESA_VAAPI_MSVDX_STATE_H
#define REMESA_VAAPI_MSVDX_STATE_H

#include "remesa_vaapi_h264_frame.h"
#include "remesa_vaapi_msvdx_packet.h"
#include "remesa_vaapi_surfaces.h"

#define REMESA_MSVDX_H264_FRONTEND_STATE_MAX_SIZE 60u
#define REMESA_MSVDX_H264_BACKEND_STATE_MAX_SIZE 40u
#define REMESA_MSVDX_H264_OUTPUT_STATE_SIZE 52u
#define REMESA_MSVDX_H264_OUTPUT_RELOCATIONS 3u
#define REMESA_MSVDX_H264_WEIGHTED_STATE_SIZE 260u
#define REMESA_MSVDX_H264_REFS_STATE_MAX_SIZE 168u
#define REMESA_MSVDX_H264_REFS_RELOCATIONS_MAX 32u
#define REMESA_MSVDX_H264_REF_BINDINGS_MAX REMESA_VA_H264_MAX_CONTEXT_SURFACES
#define REMESA_MSVDX_H264_VLC_REGISTER_COMMAND_SIZE 180u
#define REMESA_MSVDX_H264_VLC_SETUP_COMMAND_SIZE 188u
#define REMESA_MSVDX_H264_VLC_TABLE_WORDS 520u
#define REMESA_MSVDX_H264_VLC_TABLE_BYTES (REMESA_MSVDX_H264_VLC_TABLE_WORDS * 2u)
#define REMESA_MSVDX_H264_INTRA_CACHE_BYTES (512u * 1024u)
#define REMESA_VA_PROFILE_H264_BASELINE ((VAProfile)5)

struct remesa_vaapi_msvdx_surface_binding {
	VASurfaceID id;
	struct remesa_va_surface_info info;
};

/* Program the public PSB/MRST H.264 VLC-table address registers. This is
 * per-engine/context state and is not a substitute for the table payload DMA.
 */
int remesa_vaapi_msvdx_h264_vlc_registers_encode(uint8_t *output,
						 size_t output_bytes);
int remesa_vaapi_msvdx_h264_vlc_table_copy(uint8_t *output,
					   size_t output_bytes);

/* Encode the public conditional-skip block containing CMD_DMA for the VLC
 * codebook and the 22 consecutive table-address register values. The source
 * address remains zero and is returned as a typed BO relocation.
 */
int remesa_vaapi_msvdx_h264_vlc_setup_encode(
	uint8_t *output, size_t output_bytes, uint32_t source_bo_offset,
	struct remesa_vaapi_msvdx_relocation *source_relocation);

/* Encode the public PSB/MRST front-end register-pair commands for one
 * progressive 8-bit 4:2:0 H.264 slice. This does not emit back-end/render
 * state, BO relocations or completion commands.
 */
int remesa_vaapi_msvdx_h264_baseline_frontend_encode(
	const struct remesa_va_h264_frame *frame, VAProfile profile,
	size_t slice_index,
	uint8_t *output, size_t output_bytes);

/* Encode the public MSVDX RENDEC back-end control/H.264 register chunks for
 * one progressive Baseline slice. The colocated-parameter address is zeroed;
 * its byte offset in output is returned for kernel relocation.
 */
int remesa_vaapi_msvdx_h264_baseline_backend_encode(
	const struct remesa_va_h264_frame *frame, VAProfile profile,
	size_t slice_index, uint8_t *output, size_t output_bytes,
	struct remesa_vaapi_msvdx_relocation *colocated_relocation);

/* Encode the output-size/stride/reconstruction/cache RENDEC chunks for a
 * single-slice IDR or unweighted P slice. Output BO ownership is represented
 * by typed relocations; this function never embeds caller GPU addresses.
 */
int remesa_vaapi_msvdx_h264_baseline_output_encode(
	const struct remesa_va_h264_frame *frame, VAProfile profile,
	size_t slice_index, const struct remesa_va_surface_info *surface,
	uint8_t *output, size_t output_bytes,
	struct remesa_vaapi_msvdx_relocation *relocations,
	size_t relocation_capacity, size_t *relocation_count);

/* Encode the Baseline P-slice weighted-factor/offset RENDEC block. The block
 * is empty when weighted_pred_flag is clear; B-slice weighted prediction is
 * outside this profile implementation.
 */
int remesa_vaapi_msvdx_h264_baseline_weights_encode(
	const struct remesa_va_h264_frame *frame, VAProfile profile,
	size_t slice_index, uint8_t *output, size_t output_bytes,
	size_t *output_size);

/* Encode the H.264 L0 reference-index and DPB address chunks for a progressive
 * Baseline P slice. Each referenced surface must resolve to an owned NV12 BO.
 */
int remesa_vaapi_msvdx_h264_baseline_references_encode(
	const struct remesa_va_h264_frame *frame, VAProfile profile,
	size_t slice_index,
	const struct remesa_vaapi_msvdx_surface_binding *bindings,
	size_t binding_count, uint8_t *output, size_t output_bytes,
	struct remesa_vaapi_msvdx_relocation *relocations,
	size_t relocation_capacity, size_t *relocation_count,
	size_t *output_size);

#endif
