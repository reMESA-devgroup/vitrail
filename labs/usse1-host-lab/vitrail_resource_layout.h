/* SPDX-License-Identifier: MIT */
#ifndef REMESA_RESOURCE_LAYOUT_H
#define REMESA_RESOURCE_LAYOUT_H
#include <stdint.h>
#include <stddef.h>
#include <errno.h>
#define REMESA_TEXTURE_LEVELS 32u
struct remesa_texture_level {
   uint32_t width, height, stride;
   size_t offset, bytes;
};
struct remesa_texture_layout {
   uint32_t count, pages;
   size_t bytes;
   struct remesa_texture_level levels[REMESA_TEXTURE_LEVELS];
};
#endif
