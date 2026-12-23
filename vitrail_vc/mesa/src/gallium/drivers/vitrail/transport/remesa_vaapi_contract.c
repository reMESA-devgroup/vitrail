/* SPDX-License-Identifier: MIT */
#include "remesa_vaapi_contract.h"

#include <errno.h>
#include <limits.h>
#include <string.h>

static const struct remesa_va029_capability psb_caps[] = {
 { REMESA_VA029_MPEG2_MAIN, REMESA_VA029_ENTRYPOINT_VLD, REMESA_VA_CODEC_MPEG2 },
 { REMESA_VA029_MPEG4_SIMPLE, REMESA_VA029_ENTRYPOINT_VLD, REMESA_VA_CODEC_MPEG4 },
 { REMESA_VA029_MPEG4_ADVANCED_SIMPLE, REMESA_VA029_ENTRYPOINT_VLD, REMESA_VA_CODEC_MPEG4 },
 { REMESA_VA029_H264_BASELINE, REMESA_VA029_ENTRYPOINT_VLD, REMESA_VA_CODEC_H264 },
 { REMESA_VA029_H264_MAIN, REMESA_VA029_ENTRYPOINT_VLD, REMESA_VA_CODEC_H264 },
 { REMESA_VA029_H264_HIGH, REMESA_VA029_ENTRYPOINT_VLD, REMESA_VA_CODEC_H264 },
 { REMESA_VA029_VC1_SIMPLE, REMESA_VA029_ENTRYPOINT_VLD, REMESA_VA_CODEC_VC1 },
 { REMESA_VA029_VC1_MAIN, REMESA_VA029_ENTRYPOINT_VLD, REMESA_VA_CODEC_VC1 },
	{ REMESA_VA029_VC1_ADVANCED, REMESA_VA029_ENTRYPOINT_VLD, REMESA_VA_CODEC_VC1 },
	{ REMESA_VA029_MPEG2_SIMPLE, REMESA_VA029_ENTRYPOINT_MOCOMP, REMESA_VA_CODEC_MPEG2 },
};

size_t
remesa_va029_capabilities(struct remesa_va029_capability *out, size_t capacity)
{
 size_t n = sizeof(psb_caps) / sizeof(psb_caps[0]);
 size_t copied = capacity < n ? capacity : n;
 if (out && copied)
  memcpy(out, psb_caps, copied * sizeof(*out));
 return n;
}

int
remesa_va029_profile_supported(uint32_t profile)
{
 size_t i;
 for (i = 0; i < sizeof(psb_caps) / sizeof(psb_caps[0]); i++)
  if (psb_caps[i].profile == profile)
   return 1;
 return 0;
}

int
remesa_va029_entrypoint_supported(uint32_t profile, uint32_t entrypoint)
{
 size_t i;
 for (i = 0; i < sizeof(psb_caps) / sizeof(psb_caps[0]); i++)
  if (psb_caps[i].profile == profile && psb_caps[i].entrypoint == entrypoint)
   return 1;
 return 0;
}

int
remesa_va_nv12_layout(uint32_t width, uint32_t height,
                      struct remesa_va_nv12_layout *layout)
{
 uint64_t pitch, luma, total;
 if (!layout || !width || !height || (width & 1u) || (height & 1u) ||
     width > 4096 || height > 4096)
  return -EINVAL;

 /* Match the public PSB/MRST surface allocator: pitch buckets follow width,
  * while the UV plane starts after the visible luma height. */
 if (width <= 512)
  pitch = 512;
 else if (width <= 1024)
  pitch = 1024;
 else if (width <= 1280)
  pitch = 1280;
 else if (width <= 2048)
  pitch = 2048;
 else
  pitch = 4096;

 luma = pitch * height;
 total = luma + luma / 2u;
 if (pitch > UINT32_MAX || luma > UINT32_MAX || total > UINT32_MAX)
  return -EOVERFLOW;

 layout->width = width;
 layout->height = height;
 layout->pitch = (uint32_t)pitch;
 layout->allocated_height = height;
 layout->luma_bytes = luma;
 layout->chroma_offset = luma;
 layout->total_bytes = total;
 return 0;
}

int
remesa_va_surface_begin_decode(struct remesa_va_surface_lifetime *s,
                               uint64_t fence)
{
 if (!s || !fence)
  return -EINVAL;
 if (s->state != REMESA_VA_SURFACE_FREE || s->export_refs)
  return -EBUSY;
 s->decode_fence = fence;
 s->display_fence = 0;
 s->state = REMESA_VA_SURFACE_DECODING;
 return 0;
}

int
remesa_va_surface_submit_decode(struct remesa_va_surface_lifetime *s)
{
 if (!s || !s->decode_fence)
  return -EINVAL;
 if (s->state != REMESA_VA_SURFACE_DECODING)
  return -EINVAL;
 s->state = REMESA_VA_SURFACE_SUBMITTED;
 return 0;
}

int
remesa_va_surface_decode_retired(struct remesa_va_surface_lifetime *s,
                                 uint64_t fence, int visible)
{
 if (!s || !fence || s->state != REMESA_VA_SURFACE_SUBMITTED ||
     s->decode_fence != fence)
  return -EINVAL;
 if (!visible) {
  s->state = REMESA_VA_SURFACE_QUARANTINED;
  return -EIO;
 }
 s->decode_fence = 0;
 s->state = REMESA_VA_SURFACE_READY;
 return 0;
}

int
remesa_va_surface_begin_display(struct remesa_va_surface_lifetime *s,
                                uint64_t fence)
{
 if (!s || !fence)
  return -EINVAL;
 if (s->state != REMESA_VA_SURFACE_READY)
  return -EBUSY;
 s->display_fence = fence;
 s->state = REMESA_VA_SURFACE_DISPLAYED;
 return 0;
}

int
remesa_va_surface_display_retired(struct remesa_va_surface_lifetime *s,
                                  uint64_t fence)
{
 if (!s || !fence || s->state != REMESA_VA_SURFACE_DISPLAYED ||
     s->display_fence != fence)
  return -EINVAL;
 s->display_fence = 0;
 s->state = REMESA_VA_SURFACE_READY;
 return 0;
}

int
remesa_va_surface_export_get(struct remesa_va_surface_lifetime *s)
{
 if (!s || s->state == REMESA_VA_SURFACE_FREE ||
     s->state == REMESA_VA_SURFACE_QUARANTINED)
  return -EINVAL;
 if (s->export_refs == UINT32_MAX)
  return -EOVERFLOW;
 s->export_refs++;
 return 0;
}

int
remesa_va_surface_export_put(struct remesa_va_surface_lifetime *s)
{
 if (!s || !s->export_refs)
  return -EINVAL;
 s->export_refs--;
 return 0;
}

int
remesa_va_surface_reference_get(struct remesa_va_surface_lifetime *s)
{
 if (!s || (s->state != REMESA_VA_SURFACE_READY &&
            s->state != REMESA_VA_SURFACE_DISPLAYED))
  return -EBUSY;
 if (s->reference_users == UINT32_MAX)
  return -EOVERFLOW;
 s->reference_users++;
 return 0;
}

int
remesa_va_surface_reference_put(struct remesa_va_surface_lifetime *s)
{
 if (!s || !s->reference_users)
  return -EINVAL;
 s->reference_users--;
 return 0;
}

int
remesa_va_surface_recycle(struct remesa_va_surface_lifetime *s)
{
 if (!s || s->state != REMESA_VA_SURFACE_READY || s->export_refs ||
     s->reference_users ||
     s->decode_fence || s->display_fence)
  return -EBUSY;
 s->surface_cookie = 0;
 s->state = REMESA_VA_SURFACE_FREE;
 return 0;
}

void
remesa_va_surface_quarantine(struct remesa_va_surface_lifetime *s)
{
 if (s)
  s->state = REMESA_VA_SURFACE_QUARANTINED;
}
