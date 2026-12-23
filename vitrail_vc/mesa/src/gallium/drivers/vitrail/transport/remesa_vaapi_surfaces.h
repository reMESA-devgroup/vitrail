/* SPDX-License-Identifier: MIT */
#ifndef REMESA_VAAPI_SURFACES_H
#define REMESA_VAAPI_SURFACES_H

#include <stddef.h>
#include <stdint.h>
#include <va/va_drmcommon.h>

#define REMESA_VA_SURFACE_LIMIT 64u
#define REMESA_VA_PENDING_JOB_LIMIT 16u

struct remesa_va_video;
struct remesa_va_surface_token { uint64_t owner, serial; };
struct remesa_va_surface_info {
	uint32_t width, height, pitch, allocated_height;
	uint32_t handle;
	uint64_t chroma_offset, bytes;
};

/* Owns a duplicated DRM fd. Requires reMESA render-node VIDEO_BO_CREATE and PRIME export. */
int remesa_va_video_open(int drm_fd, struct remesa_va_video **out);
int remesa_va_video_create_nv12(struct remesa_va_video *, uint32_t width,
				uint32_t height,
				struct remesa_va_surface_token *out,
				struct remesa_va_surface_info *info);
/* Allocate a zeroed linear public GEM BO for decoder-private staging data. */
int remesa_va_video_create_storage(struct remesa_va_video *, uint32_t bytes,
				   struct remesa_va_surface_token *out,
				   struct remesa_va_surface_info *info);
/* Replace the BO contents under DMA-BUF CPU-access synchronization; unused
 * allocation bytes are zeroed before the supplied payload is copied. */
int remesa_va_video_write_storage(struct remesa_va_video *,
				  struct remesa_va_surface_token,
				  const void *data, uint32_t bytes);
/* Read a synchronized NV12 rectangle from an owned decoder surface into a
 * caller-owned linear NV12 image buffer.
 */
int remesa_va_video_read_nv12(struct remesa_va_video *,
			      struct remesa_va_surface_token,
			      uint32_t x, uint32_t y, uint32_t width, uint32_t height,
			      void *destination, size_t destination_bytes,
			      uint32_t destination_width,
			      uint32_t destination_height,
			      uint32_t destination_pitch,
			      uint64_t destination_chroma_offset);
int remesa_va_video_export_nv12(struct remesa_va_video *,
				struct remesa_va_surface_token, uint32_t flags,
				VADRMPRIMESurfaceDescriptor *out);
int remesa_va_video_destroy_surface(struct remesa_va_video *,
				    struct remesa_va_surface_token);
int remesa_va_video_close(struct remesa_va_video **);

#endif
