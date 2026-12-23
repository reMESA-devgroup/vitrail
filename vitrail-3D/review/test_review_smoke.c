/* SPDX-License-Identifier: MIT */
/* Standalone host fixture for the selected review helpers. Not a GPU test. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "remesa/draw_packet.h"
#include "remesa/resource.h"
#include "vitrail_resource_layout.h"

int main(void)
{
   const float v[3][4] = {{0, 0, 0, 1}, {16, 0, 0, 1}, {0, 16, 0, 1}};
   const uint16_t ix[3] = {0, 1, 2}, badix[3] = {0, 1, 3};
   struct remesa_draw_packet p;
   assert(remesa_draw_packet_build(&p, v, 3, ix, 3, 0xff00ff00u)
          == REMESA_PACKET_OK);
   assert(remesa_draw_packet_validate(&p) == REMESA_PACKET_OK);
   assert(remesa_draw_packet_build(&p, v, 3, badix, 3, 0)
          == REMESA_PACKET_INVALID);
   assert(remesa_draw_packet_validate(&p) == REMESA_PACKET_OK);

   struct remesa_resource r;
   assert(remesa_resource_init(&r, 1, 4096) == REMESA_OK);
   assert(remesa_resource_map(&r, 4096, 4096) == REMESA_OK);
   assert(remesa_resource_begin(&r, 7) == REMESA_OK);
   assert(remesa_resource_readable(&r, 0, 4) == REMESA_UNPUBLISHED);
   assert(remesa_resource_retire(&r, 8) == REMESA_INVALID);
   assert(remesa_resource_unmap(&r) == REMESA_BUSY);
   assert(remesa_resource_retire(&r, 7) == REMESA_OK);
   assert(remesa_resource_publish(&r, 7) == REMESA_OK);
   assert(remesa_resource_readable(&r, 0, 4096) == REMESA_OK);
   assert(remesa_resource_readable(&r, 4095, 2) == REMESA_INVALID);
   assert(remesa_resource_unmap(&r) == REMESA_OK);
   assert(remesa_resource_readable(&r, 0, 4) == REMESA_UNPUBLISHED);

   struct remesa_resource_limits limits = {
      .max_width = 64, .max_height = 64, .row_alignment = 32,
      .max_resource_bytes = 65536
   };
   struct remesa_resource_layout layout;
   assert(remesa_resource_layout(&limits, 16, 16, 4, &layout) == 0);
   assert(layout.stride == 64 && layout.bytes == 1024 && layout.pages == 1);
   assert(remesa_resource_layout(&limits, 65, 16, 4, &layout) == EINVAL);
   struct remesa_drawable_layout drawable;
   assert(remesa_drawable_layout(&limits, 16, 16, true, 4, 65536,
                                 &drawable) == 0);
   assert(drawable.count == 3 && drawable.total_bytes == 12288);
   struct remesa_texture_layout texture;
   assert(remesa_texture_layout(&limits, 16, 16, 4, 4, &texture) == 0);
   assert(texture.count == 5 && texture.levels[4].width == 1);
   puts("PASS: portable review packet, resource lifetime and layout (host only)");
   return 0;
}
