/* SPDX-License-Identifier: MIT
 * Demonstrate public semantic draw and lifetime contracts on a host.
 * No GPU access, MMIO or real completion receipt.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "remesa/draw_packet.h"
#include "remesa/resource.h"

int main(void)
{
    static const float p[3][4] = {
        {4, 4, 0.5f, 1}, {28, 4, 0.5f, 1}, {16, 28, 0.5f, 1}
    };
    const uint16_t indices[3] = {0, 1, 2};
    const uint16_t bad_indices[3] = {0, 1, 3};
    struct remesa_draw_packet packet, old;
    struct remesa_resource resource;

    assert(remesa_draw_packet_build(&packet, p, 3, indices, 3, 0xff00ff00u)
           == REMESA_PACKET_OK);
    assert(remesa_draw_packet_validate(&packet) == REMESA_PACKET_OK);
    assert(packet.width == 32 && packet.height == 32 && packet.index_count == 3);
    memcpy(&old, &packet, sizeof old);
    assert(remesa_draw_packet_build(&packet, p, 3, bad_indices, 3, 0xff00ff00u)
           == REMESA_PACKET_INVALID);
    assert(!memcmp(&old, &packet, sizeof old));

    assert(remesa_resource_init(&resource, 1, 4096) == REMESA_OK);
    assert(remesa_resource_map(&resource, 0x10000, 4096) == REMESA_OK);
    assert(remesa_resource_begin(&resource, 7) == REMESA_OK);
    assert(remesa_resource_unmap(&resource) == REMESA_BUSY);
    assert(remesa_resource_readable(&resource, 0, 4) == REMESA_UNPUBLISHED);
    assert(remesa_resource_retire(&resource, 6) == REMESA_INVALID);
    /* Synthetic identity models a receipt only. Never use it for a real job. */
    assert(remesa_resource_retire(&resource, 7) == REMESA_OK);
    assert(remesa_resource_readable(&resource, 0, 4) == REMESA_UNPUBLISHED);
    assert(remesa_resource_publish(&resource, 7) == REMESA_OK);
    assert(remesa_resource_readable(&resource, 4092, 4) == REMESA_OK);
    assert(remesa_resource_readable(&resource, 4092, 8) == REMESA_INVALID);
    assert(remesa_resource_unmap(&resource) == REMESA_OK);
    assert(remesa_resource_begin(&resource, 8) == REMESA_BUSY);
    puts("PASS public draw and modeled resource lifecycle; no GPU");
    return 0;
}
