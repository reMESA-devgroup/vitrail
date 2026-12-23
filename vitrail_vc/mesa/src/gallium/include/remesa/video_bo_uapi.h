/* SPDX-License-Identifier: MIT */
#ifndef REMESA_VIDEO_BO_UAPI_H
#define REMESA_VIDEO_BO_UAPI_H
#include <linux/types.h>
#ifdef __KERNEL__
#include <drm/drm.h>
#else
#include <drm.h>
#endif
/* Allocate an ordinary file-owned, linear public GEM object. No mapping,
 * execution, raw GPU address, private BO access or KMS authority is granted. */
#define DRM_REMESA_VIDEO_BO_CREATE 29
#define REMESA_VIDEO_BO_VERSION 1u
#define REMESA_VIDEO_BO_MAX_BYTES (16u * 1024u * 1024u)
#define REMESA_VIDEO_BO_ALIGNMENT 4096u
struct remesa_video_bo_create {
 __u32 version, flags;
 __aligned_u64 bytes;
 __u32 handle, reserved;
 __aligned_u64 allocation_bytes;
};
#define DRM_IOCTL_REMESA_VIDEO_BO_CREATE \
 DRM_IOWR(DRM_COMMAND_BASE + DRM_REMESA_VIDEO_BO_CREATE, struct remesa_video_bo_create)
/* Fixed 4 KiB pages on the supported x86 Poulsbo target. Validate before
 * rounding. The reply remains untouched on every conclusive refusal. */
static inline int remesa_video_bo_request_valid(const struct remesa_video_bo_create *r)
{
 return r && r->version == REMESA_VIDEO_BO_VERSION && !r->flags &&
  r->bytes && r->bytes <= REMESA_VIDEO_BO_MAX_BYTES && !r->handle &&
  !r->reserved && !r->allocation_bytes;
}
static inline __u64 remesa_video_bo_round(__u64 bytes)
{
 return bytes && bytes <= REMESA_VIDEO_BO_MAX_BYTES ?
  (bytes + REMESA_VIDEO_BO_ALIGNMENT - 1u) & ~((__u64)REMESA_VIDEO_BO_ALIGNMENT - 1u) : 0;
}
static inline int remesa_video_bo_reply_valid(const struct remesa_video_bo_create *before,
 const struct remesa_video_bo_create *after)
{
 return remesa_video_bo_request_valid(before) && after &&
  after->version == before->version && after->flags == before->flags &&
  after->bytes == before->bytes && !after->reserved && after->handle &&
  after->allocation_bytes == remesa_video_bo_round(before->bytes);
}
#endif
