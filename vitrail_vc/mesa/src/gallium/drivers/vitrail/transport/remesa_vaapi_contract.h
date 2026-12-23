/* SPDX-License-Identifier: MIT */
#ifndef REMESA_VAAPI_CONTRACT_H
#define REMESA_VAAPI_CONTRACT_H

#include <stddef.h>
#include <stdint.h>

/* These VA 0.29 numbers describe the historical psb_drv_video ABI only.
 * They are never passed to a modern libva vtable. */
enum remesa_va029_profile {
	REMESA_VA029_MPEG2_SIMPLE = 0,
	REMESA_VA029_MPEG2_MAIN = 1,
	REMESA_VA029_MPEG4_SIMPLE = 2,
	REMESA_VA029_MPEG4_ADVANCED_SIMPLE = 3,
	REMESA_VA029_H264_BASELINE = 5,
	REMESA_VA029_H264_MAIN = 6,
	REMESA_VA029_H264_HIGH = 7,
	REMESA_VA029_VC1_SIMPLE = 8,
	REMESA_VA029_VC1_MAIN = 9,
	REMESA_VA029_VC1_ADVANCED = 10,
};

enum remesa_va029_entrypoint {
	REMESA_VA029_ENTRYPOINT_VLD = 1,
	REMESA_VA029_ENTRYPOINT_MOCOMP = 4,
};

enum remesa_va_codec {
	REMESA_VA_CODEC_MPEG2 = 1,
	REMESA_VA_CODEC_MPEG4,
	REMESA_VA_CODEC_H264,
	REMESA_VA_CODEC_VC1,
};

struct remesa_va029_capability {
	uint32_t profile;
	uint32_t entrypoint;
	enum remesa_va_codec codec;
};

struct remesa_va_nv12_layout {
	uint32_t width;
	uint32_t height;
	uint32_t pitch;
	uint32_t allocated_height;
	uint64_t luma_bytes;
	uint64_t chroma_offset;
	uint64_t total_bytes;
};

enum remesa_va_surface_state {
	REMESA_VA_SURFACE_FREE = 0,
	REMESA_VA_SURFACE_DECODING,
	REMESA_VA_SURFACE_SUBMITTED,
	REMESA_VA_SURFACE_READY,
	REMESA_VA_SURFACE_DISPLAYED,
	REMESA_VA_SURFACE_QUARANTINED,
};

/* This is a userspace bookkeeping contract, not a DRM fence or proof that a
 * hardware operation retired. Hardware retirement must be confirmed by the
 * kernel backend before decode_retired/display_retired are called. */
struct remesa_va_surface_lifetime {
	uint64_t surface_cookie;
	uint64_t decode_fence;
	uint64_t display_fence;
	uint32_t export_refs;
	/* Jobs that read this surface as a DPB/reference input. A caller must
	 * increment before publishing a decode job and decrement only after its
	 * kernel fence retires. An ambiguous completion keeps the hold in place.
	 */
	uint32_t reference_users;
	enum remesa_va_surface_state state;
};

size_t remesa_va029_capabilities(struct remesa_va029_capability *out,
				 size_t capacity);
int remesa_va029_profile_supported(uint32_t profile);
int remesa_va029_entrypoint_supported(uint32_t profile,
				     uint32_t entrypoint);
int remesa_va_nv12_layout(uint32_t width, uint32_t height,
			  struct remesa_va_nv12_layout *layout);
int remesa_va_surface_begin_decode(struct remesa_va_surface_lifetime *surface,
				   uint64_t fence);
int remesa_va_surface_submit_decode(struct remesa_va_surface_lifetime *surface);
int remesa_va_surface_decode_retired(struct remesa_va_surface_lifetime *surface,
				     uint64_t fence, int visible);
int remesa_va_surface_begin_display(struct remesa_va_surface_lifetime *surface,
				    uint64_t fence);
int remesa_va_surface_display_retired(struct remesa_va_surface_lifetime *surface,
				      uint64_t fence);
int remesa_va_surface_export_get(struct remesa_va_surface_lifetime *surface);
int remesa_va_surface_export_put(struct remesa_va_surface_lifetime *surface);
int remesa_va_surface_reference_get(struct remesa_va_surface_lifetime *surface);
int remesa_va_surface_reference_put(struct remesa_va_surface_lifetime *surface);
int remesa_va_surface_recycle(struct remesa_va_surface_lifetime *surface);
void remesa_va_surface_quarantine(struct remesa_va_surface_lifetime *surface);

#endif
