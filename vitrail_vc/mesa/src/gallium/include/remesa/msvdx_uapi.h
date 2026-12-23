/* SPDX-License-Identifier: MIT */
#ifndef REMESA_MSVDX_UAPI_H
#define REMESA_MSVDX_UAPI_H

#include <linux/types.h>
#include <drm/drm.h>

/* Per-file transactional MSVDX submit ABI. This command number is reserved
 * for the implementation; until a kernel handler is installed, callers must
 * continue to treat decode as unavailable.
 */
#define DRM_REMESA_MSVDX_SUBMIT 27
#define DRM_IOCTL_REMESA_MSVDX_SUBMIT \
	DRM_IOWR(DRM_COMMAND_BASE + DRM_REMESA_MSVDX_SUBMIT, \
		 struct remesa_msvdx_submit_request)

/* Read-only capability query. The normal capability means physical H.264
 * qualification. TEST_ONLY is a separate opt-in for a test process and does
 * not qualify the build/device.
 */
#define DRM_REMESA_MSVDX_GET_CAPS 28
#define DRM_IOCTL_REMESA_MSVDX_GET_CAPS \
	DRM_IOWR(DRM_COMMAND_BASE + DRM_REMESA_MSVDX_GET_CAPS, \
		 struct remesa_msvdx_caps_query)

#define REMESA_MSVDX_UAPI_VERSION 1u
#define REMESA_MSVDX_CAPS_UAPI_VERSION 1u
#define REMESA_MSVDX_CAP_H264_BASELINE (1u << 0)
/* Explicit opt-in capability used only by the physical qualification harness.
 * It is never equivalent to a qualified capability in normal DDI operation.
 */
#define REMESA_MSVDX_CAP_H264_BASELINE_TEST_ONLY (1u << 1)
#define REMESA_MSVDX_UAPI_MAX_SLICES 64u
#define REMESA_MSVDX_UAPI_MAX_RESOURCES 24u
#define REMESA_MSVDX_UAPI_MAX_RELOCS_PER_SLICE 42u
#define REMESA_MSVDX_UAPI_MAX_RELOCATIONS \
	(REMESA_MSVDX_UAPI_MAX_SLICES * REMESA_MSVDX_UAPI_MAX_RELOCS_PER_SLICE)

enum remesa_msvdx_uapi_resource_role {
	REMESA_MSVDX_UAPI_BITSTREAM = 1,
	REMESA_MSVDX_UAPI_CURRENT_SURFACE = 2,
	REMESA_MSVDX_UAPI_COLOCATED = 3,
	REMESA_MSVDX_UAPI_INTRA_CACHE = 4,
	REMESA_MSVDX_UAPI_REFERENCE_SURFACE = 5,
	REMESA_MSVDX_UAPI_H264_VLC_TABLE = 6,
	REMESA_MSVDX_UAPI_PRELOAD = 7,
	REMESA_MSVDX_UAPI_LLDMA_DESCRIPTOR = 8,
	REMESA_MSVDX_UAPI_COMMAND_BUFFER = 9,
};

enum remesa_msvdx_uapi_access {
	REMESA_MSVDX_UAPI_READ = 1,
	REMESA_MSVDX_UAPI_WRITE = 2,
	REMESA_MSVDX_UAPI_READ_WRITE = 3,
};

enum remesa_msvdx_uapi_segment {
	REMESA_MSVDX_UAPI_SEGMENT_BACKEND = 2,
	REMESA_MSVDX_UAPI_SEGMENT_REFERENCES = 3,
	REMESA_MSVDX_UAPI_SEGMENT_OUTPUT = 4,
	REMESA_MSVDX_UAPI_SEGMENT_SLICE = 5,
	REMESA_MSVDX_UAPI_SEGMENT_RENDER_HEADER = 6,
	REMESA_MSVDX_UAPI_SEGMENT_PRELOAD_LLDMA = 7,
	REMESA_MSVDX_UAPI_SEGMENT_VLC_SETUP = 8,
};

struct remesa_msvdx_uapi_resource {
	__u32 handle;
	__u32 role;
	__u32 access;
	__u32 bytes;
	/* VA surface ID for surface roles; must be UINT32_MAX for internal BOs. */
	__u32 surface_id;
	/* NV12 chroma plane byte offset; zero for internal BOs. */
	__u32 plane_offset;
	__u32 reserved;
};

struct remesa_msvdx_uapi_slice {
	/* Offsets are within the single command BO. */
	__u32 command_offset;
	__u32 command_bytes;
	__u32 lldma_offset;
	__u32 lldma_bytes;
	__u32 first_macroblock;
	__u32 last_macroblock;
	__u32 operating_mode;
	__u32 flags;
};

struct remesa_msvdx_uapi_relocation {
	__u32 slice_index;
	__u32 segment;
	/* Offset within command stream, or within the separate LLDMA area. */
	__u32 command_offset;
	__u32 source_resource_index;
	__u32 source_offset;
	__u32 source_bytes;
	__u32 role;
	__u32 reserved;
};

struct remesa_msvdx_submit_request {
	__u32 version;
	__u32 flags;
	/* Opaque context key, scoped to this DRM file by the kernel. */
	__aligned_u64 context_cookie;
	__u32 resource_count;
	__u32 slice_count;
	__u32 relocation_count;
	__u32 reserved0;
	__aligned_u64 resources_ptr;
	__aligned_u64 slices_ptr;
	__aligned_u64 relocations_ptr;
	/* Input -1; output is an installed sync_file descriptor. */
	__s32 out_fence_fd;
	__u32 reserved1;
	__aligned_u64 sequence;
};

struct remesa_msvdx_caps_query {
	__u32 version;
	__u32 size;
	/* Output fields; they must be zero on input. */
	__u32 caps;
	__u32 max_width;
	__u32 max_height;
	__u32 max_slices;
	__u32 reserved[2];
};

static inline int
remesa_msvdx_caps_query_valid(const struct remesa_msvdx_caps_query *query)
{
	return query && query->version == REMESA_MSVDX_CAPS_UAPI_VERSION &&
		query->size == sizeof(*query) && !query->caps &&
		!query->max_width && !query->max_height && !query->max_slices &&
		!query->reserved[0] && !query->reserved[1];
}

static inline void
remesa_msvdx_caps_query_reply(struct remesa_msvdx_caps_query *query,
			      int h264_qualified, int h264_test_only)
{
	query->caps = 0;
	query->max_width = 0;
	query->max_height = 0;
	query->max_slices = 0;
	if (!h264_qualified && !h264_test_only)
		return;
	query->caps = h264_qualified ? REMESA_MSVDX_CAP_H264_BASELINE :
		REMESA_MSVDX_CAP_H264_BASELINE_TEST_ONLY;
	query->max_width = 2048;
	query->max_height = 2048;
	query->max_slices = REMESA_MSVDX_UAPI_MAX_SLICES;
}

static inline int
remesa_msvdx_submit_request_valid(const struct remesa_msvdx_submit_request *r)
{
	if (!r || r->version != REMESA_MSVDX_UAPI_VERSION || r->flags ||
	    !r->context_cookie || r->reserved0 || r->reserved1 ||
	    r->out_fence_fd != -1 || r->sequence ||
	    !r->resource_count || r->resource_count > REMESA_MSVDX_UAPI_MAX_RESOURCES ||
	    !r->slice_count || r->slice_count > REMESA_MSVDX_UAPI_MAX_SLICES ||
	    !r->relocation_count ||
	    r->relocation_count > REMESA_MSVDX_UAPI_MAX_RELOCATIONS ||
	    !r->resources_ptr || !r->slices_ptr || !r->relocations_ptr ||
	    (r->resources_ptr & 7u) || (r->slices_ptr & 7u) ||
	    (r->relocations_ptr & 7u))
		return 0;
	if (r->resources_ptr > ~(__u64)0 -
		(__u64)r->resource_count * sizeof(struct remesa_msvdx_uapi_resource) ||
	    r->slices_ptr > ~(__u64)0 -
		(__u64)r->slice_count * sizeof(struct remesa_msvdx_uapi_slice) ||
	    r->relocations_ptr > ~(__u64)0 -
		(__u64)r->relocation_count *
		sizeof(struct remesa_msvdx_uapi_relocation))
		return 0;
	return 1;
}

#endif
