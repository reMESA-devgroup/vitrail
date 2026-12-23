/* SPDX-License-Identifier: MIT */

#include "vitrail_msvdx.h"

#include <drm.h>
#include <errno.h>
#include <string.h>
#include <sys/ioctl.h>

/* Keep the experimental ioctl out of the upstream DRM headers */
#define VITRAIL_MSVDX_CAPS_VERSION 1u
#define VITRAIL_MSVDX_CAP_QUALIFIED (1u << 0)
#define VITRAIL_MSVDX_CAP_TEST_ONLY (1u << 1)
#define VITRAIL_MSVDX_MAX_SLICE_BYTES UINT16_MAX
#define VITRAIL_MSVDX_MAX_DIMENSION 2048u
#define VITRAIL_MSVDX_MAX_SLICES 64u

struct vitrail_msvdx_caps_query {
   uint32_t version;
   uint32_t size;
   uint32_t caps;
   uint32_t max_width;
   uint32_t max_height;
   uint32_t max_slices;
   uint32_t reserved[2];
};

#define VITRAIL_MSVDX_GET_CAPS \
   DRM_IOWR(DRM_COMMAND_BASE + 28, struct vitrail_msvdx_caps_query)

_Static_assert(sizeof(struct vitrail_msvdx_caps_query) == 32,
               "MSVDX capability query layout");

static int
msvdx_ioctl(int fd, unsigned long request, void *arg)
{
   int ret;
   do {
      ret = ioctl(fd, request, arg);
   } while (ret < 0 && errno == EINTR);
   return ret;
}

int
vitrail_msvdx_query_caps(int fd, bool allow_test,
                       vitrail_msvdx_ioctl_fn ioctl_fn,
                       struct vitrail_msvdx_caps *caps)
{
   struct vitrail_msvdx_caps_query query = {
      .version = VITRAIL_MSVDX_CAPS_VERSION,
      .size = sizeof(query),
   };

   if (!caps)
      return -EINVAL;

   *caps = (struct vitrail_msvdx_caps){0};
   if (fd < 0)
      return -EINVAL;

   if (!ioctl_fn)
      ioctl_fn = msvdx_ioctl;
   errno = 0;
   int ret = ioctl_fn(fd, VITRAIL_MSVDX_GET_CAPS, &query);
   if (ret)
      return ret < 0 && errno ? -errno : -EIO;

   if (query.version != VITRAIL_MSVDX_CAPS_VERSION ||
       query.size != sizeof(query) || query.reserved[0] || query.reserved[1])
      return -EPROTO;

   enum vitrail_msvdx_admission admission;
   /* Even Potato500 has to show its credentials before decoding. */
   switch (query.caps) {
   case 0:
      return query.max_width || query.max_height || query.max_slices ?
             -EPROTO : 0;
   case VITRAIL_MSVDX_CAP_QUALIFIED:
      admission = VITRAIL_MSVDX_QUALIFIED;
      break;
   case VITRAIL_MSVDX_CAP_TEST_ONLY:
      admission = VITRAIL_MSVDX_TEST_ONLY;
      break;
   default:
      return -EPROTO;
   }

   if (query.max_width < 16 || query.max_width > VITRAIL_MSVDX_MAX_DIMENSION ||
       query.max_height < 16 || query.max_height > VITRAIL_MSVDX_MAX_DIMENSION ||
       !query.max_slices || query.max_slices > VITRAIL_MSVDX_MAX_SLICES)
      return -EPROTO;
   if (admission == VITRAIL_MSVDX_TEST_ONLY && !allow_test)
      return 0;

   *caps = (struct vitrail_msvdx_caps) {
      .admission = admission,
      .max_width = query.max_width,
      .max_height = query.max_height,
      .max_slices = query.max_slices,
   };
   return 0;
}

int
vitrail_msvdx_pack_slice(unsigned count, const void *const *buffers,
                       const unsigned *sizes, void *dst, size_t dst_size,
                       size_t *written)
{
   uint8_t head[5];
   size_t head_size = 0, total = 0;

   if (!written)
      return -EINVAL;
   *written = 0;
   if (!count || !buffers || !sizes || !dst)
      return -EINVAL;

   /* The VA frontend may supply the start code in its own buffer */
   for (unsigned i = 0; i < count; i++) {
      if (!sizes[i])
         continue;
      if (!buffers[i])
         return -EINVAL;
      if (sizes[i] > VITRAIL_MSVDX_MAX_SLICE_BYTES + 4u - total)
         return -E2BIG;
      for (unsigned j = 0; j < sizes[i] && head_size < sizeof(head); j++)
         head[head_size++] = ((const uint8_t *)buffers[i])[j];
      total += sizes[i];
   }

   if (head_size < 4 || head[0] || head[1])
      return -EINVAL;

   size_t prefix;
   if (head[2] == 1)
      prefix = 3;
   else if (head_size == sizeof(head) && !head[2] && head[3] == 1)
      prefix = 4;
   else
      return -EINVAL;

   size_t nal_size = total - prefix;
   if (nal_size < 2 || (head[prefix] & 0x80))
      return -EINVAL;
   unsigned nal_type = head[prefix] & 0x1f;
   if (nal_type != 1 && nal_type != 5)
      return -EOPNOTSUPP;
   if (nal_size > VITRAIL_MSVDX_MAX_SLICE_BYTES)
      return -E2BIG;
   if (nal_size > dst_size)
      return -ENOSPC;

   /* Reject a second start code rather than feed two NAL units as one */
   size_t skip = prefix;
   unsigned zeros = 0;
   for (unsigned i = 0; i < count; i++) {
      const uint8_t *src = buffers[i];
      for (unsigned j = 0; j < sizes[i]; j++) {
         if (skip) {
            skip--;
            continue;
         }
         if (src[j] == 1 && zeros == 2)
            return -EINVAL;
         zeros = src[j] == 0 ? (zeros < 2 ? zeros + 1 : 2) : 0;
      }
   }

   size_t offset = 0;
   for (unsigned i = 0; i < count; i++) {
      if (sizes[i] <= prefix) {
         prefix -= sizes[i];
         continue;
      }
      size_t size = sizes[i] - prefix;
      memcpy((uint8_t *)dst + offset,
             (const uint8_t *)buffers[i] + prefix, size);
      prefix = 0;
      offset += size;
   }

   *written = offset;
   return 0;
}
