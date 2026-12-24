/* SPDX-License-Identifier: MIT
 * Public GL_IMG_texture_compression_pvrtc API payload contract.
 * No SGX descriptor or hardware layout assumptions.
 */
#ifndef REMESA_PVRTC_API_PAYLOAD_H
#define REMESA_PVRTC_API_PAYLOAD_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
int remesa_pvrtc_api_size(uint32_t token, uint32_t w, uint32_t h,
                         uint32_t max_side, size_t *bytes);
int remesa_pvrtc_api_full_update(uint32_t token, uint32_t original_token,
                                uint32_t w, uint32_t h,
                                uint32_t x, uint32_t y,
                                uint32_t update_w, uint32_t update_h,
                                uint32_t max_side, size_t bytes,
                                bool *force_alpha_one);
#endif
