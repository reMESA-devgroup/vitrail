/* SPDX-License-Identifier: MIT */
#include "pvrtc_api_payload.h"
#include <errno.h>
#include <stdint.h>

static bool pot(uint32_t n) { return n && !(n & (n - 1)); }

/* The four format identifiers and minimum storage extents are defined by
 * Khronos IMG_texture_compression_pvrtc, rev 1.3, issues 5 and 6.
 * This validates only nonempty POT 2D compressed uploads, with a caller
 * supplied limit; it does not assert SGX storage order or native decoding. */
int remesa_pvrtc_api_size(uint32_t token, uint32_t w, uint32_t h,
                         uint32_t max_side, size_t *bytes)
{
    if (!bytes || !pot(w) || !pot(h) || w > max_side || h > max_side)
        return EINVAL;
    unsigned bpp;
    switch (token) {
    case 0x8c00: case 0x8c02: bpp = 4; break;
    case 0x8c01: case 0x8c03: bpp = 2; break;
    default: return ENOTSUP;
    }
    const uint64_t min_w = bpp == 4 ? 8 : 16;
    const uint64_t aw = w < min_w ? min_w : w;
    const uint64_t ah = h < 8 ? 8 : h;
    /* All permitted dimensions are multiples of the word geometry, so
     * dividing the width before multiplication is exact and overflow safe. */
    const uint64_t sz = (aw / (8 / bpp)) * ah;
    if (sz > SIZE_MAX) return ERANGE;
    *bytes = (size_t)sz;
    return 0;
}

int remesa_pvrtc_api_full_update(uint32_t token, uint32_t original_token,
                                uint32_t w, uint32_t h,
                                uint32_t x, uint32_t y,
                                uint32_t update_w, uint32_t update_h,
                                uint32_t max_side, size_t bytes,
                                bool *force_alpha_one)
{
    if (!force_alpha_one || token != original_token ||
        x || y || w != update_w || h != update_h)
        return EINVAL;
    size_t expected;
    int err = remesa_pvrtc_api_size(token, w, h, max_side, &expected);
    if (err) return err;
    if (bytes != expected) return EINVAL;
    *force_alpha_one = token == 0x8c00 || token == 0x8c01;
    return 0;
}
