/* SPDX-License-Identifier: MIT */
#include "host_color.h"
#include <errno.h>
int
remesa_constant_rgba32(const uint32_t rgba[4], uint32_t *out)
{
   uint32_t bytes[4], argb;
   if (!rgba || !out)
      return EINVAL;
   for (unsigned i = 0; i < 4; i++) {
      if (rgba[i] != 0 && rgba[i] != 0x3f800000)
         return ENOTSUP;
      bytes[i] = rgba[i] ? 255 : 0;
   }
   argb = (bytes[3] << 24) | (bytes[0] << 16) | (bytes[1] << 8) | bytes[2];
   /* The immediate USE encoding is channel-generic for binary32 endpoints.
  * Keep this fixed-function subset opaque; alpha blending is a separate path. */
   if (bytes[3] != 255)
      return ENOTSUP;
   *out = argb;
   return 0;
}
