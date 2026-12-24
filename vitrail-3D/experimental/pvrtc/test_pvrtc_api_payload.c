/* SPDX-License-Identifier: MIT */
#include "pvrtc_api_payload.h"
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    unsigned count = 0;
    for (unsigned fmt = 0; fmt < 4; ++fmt)
        for (uint32_t w = 1; w <= 2048; w <<= 1)
            for (uint32_t h = 1; h <= 2048; h <<= 1) {
                unsigned block_w = (fmt & 1) ? 8 : 4;
                uint32_t bx = (w + block_w - 1) / block_w;
                uint32_t by = (h + 3) / 4;
                size_t expected = 8u * (bx < 2 ? 2 : bx) *
                                             (by < 2 ? 2 : by);
                size_t actual = 17;
                bool alpha = false;
                assert(!remesa_pvrtc_api_size(0x8c00+fmt,w,h,2048,&actual));
                assert(actual == expected);
                assert(!remesa_pvrtc_api_full_update(0x8c00+fmt,0x8c00+fmt,
                    w,h,0,0,w,h,2048,actual,&alpha));
                assert(alpha == (fmt < 2));
                assert(remesa_pvrtc_api_full_update(0x8c00+fmt,0x8c00+fmt,
                    w,h,0,0,w,h,2048,actual-1,&alpha) == EINVAL);
                assert(remesa_pvrtc_api_full_update(0x8c00+fmt,0x8c00+fmt,
                    w,h,1,0,w,h,2048,actual,&alpha) == EINVAL);
                assert(remesa_pvrtc_api_full_update(0x8c00+fmt,0x8c00+fmt,
                    w,h,0,0,w,h-1,2048,actual,&alpha) == EINVAL);
                assert(alpha == (fmt < 2)); ++count;
            }
    size_t n=123; bool alpha=true;
    assert(remesa_pvrtc_api_size(0,8,8,2048,&n)==ENOTSUP && n==123);
    assert(remesa_pvrtc_api_size(0x8c00,3,8,2048,&n)==EINVAL && n==123);
    assert(remesa_pvrtc_api_size(0x8c00,0,8,2048,&n)==EINVAL && n==123);
    assert(remesa_pvrtc_api_size(0x8c00,4096,8,2048,&n)==EINVAL && n==123);
    assert(remesa_pvrtc_api_full_update(0x8c00,0x8c02,8,8,0,0,8,8,2048,32,&alpha)==EINVAL && alpha);
    printf("PASS: %u public PVRTC1 format/geometry combinations, exact payload/full update and negative checks\n",count);
    return 0;
}
